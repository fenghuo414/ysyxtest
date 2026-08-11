#include "Vtop.h"
#include "verilated.h"
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>
#include "verilated_fst_c.h"
#include "monitor/trace.h"
#include "monitor/iringbuf.h"
#include "difftest.h"

extern void init_rom(const char *filename);

extern "C" uint32_t get_mem_top();
extern "C" void mtrace_set_runtime_enabled(int enabled);
extern "C" void sdb_init(int argc, char **argv);
extern "C" void sdb_poll(void);
extern "C" void sdb_after_step(void);
extern "C" void device_timer_tick(void);
extern "C" void check_watchpoints(void);
extern "C" int npc_has_trap(void);
extern "C" int npc_get_trap_code(void);
extern "C" int npc_get_trap_pc(void);
extern "C" int npc_trap_is_illegal(void);
extern "C" void npc_clear_trap(void);

static Vtop* top = nullptr;

struct SimArgs {
    const char *hex_path = nullptr;
    const char *elf_path = nullptr;
    bool wave_enabled = false;
};

struct SimState {
    Vtop *dut = nullptr;
    VerilatedFstC *wave = nullptr;
    uint64_t time = 10;
    int exit_code = 0;
};

static bool parse_args(int argc, char **argv, SimArgs *args) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--elf") == 0) {
            if (i + 1 < argc) {
                args->elf_path = argv[++i];
            }
            continue;
        }
        if (strncmp(argv[i], "--elf=", 6) == 0) {
            args->elf_path = argv[i] + 6;
            continue;
        }
        if (strcmp(argv[i], "--wave") == 0 || strcmp(argv[i], "--trace") == 0) {
            args->wave_enabled = true;
            continue;
        }
        if (!args->hex_path && argv[i][0] != '-') {
            args->hex_path = argv[i];
        }
    }

    if (!args->hex_path) {
        std::cerr << "Usage: " << argv[0] << " program.hex [--elf program.elf] [--wave]\n";
        return false;
    }
    return true;
}

static void dump_regs() {
    static const char *names[32] = {
        "0",  "ra", "sp", "gp", "tp", "t0", "t1", "t2",
        "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
        "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
        "s8", "s9", "s10","s11","t3", "t4", "t5", "t6"
    };
    for (int i = 0; i < 32; i++) {
        printf("%-3s = 0x%08x\n", names[i], top->regs_out[i]);
    }
}

extern "C" uint32_t npc_get_pc(void) {
    return top ? top->pc : 0u;
}

extern "C" uint32_t npc_get_reg(int idx) {
    if (!top) return 0u;
    if (idx < 0 || idx > 31) return 0u;
    return top->regs_out[idx];
}

static void init_difftest(void) {
    const char *ref_so = getenv("REF_SO");
    if (ref_so) {
        difftest_init(ref_so, 0);
        if (!difftest_is_enabled()) {
            fprintf(stderr, "difftest: disabled (missing ref so). Use --ref <path> or set REF_SO.\n");
        }
    }
}

static void init_wave(SimState *sim) {
    Verilated::traceEverOn(true);
    sim->wave = new VerilatedFstC;
    sim->dut->trace(sim->wave, 99);
    sim->wave->open("wave.fst");
}

static void dump_wave(SimState *sim) {
    if (sim->wave) {
        sim->wave->dump(sim->time++);
    }
}

static void reset_dut(SimState *sim) {
    sim->dut->clk = 0;
    sim->dut->rst = 1;

    for (int i = 0; i < 10; i++) {
        sim->dut->clk = 0;
        sim->dut->eval();
        sim->dut->clk = 1;
        sim->dut->eval();
        if (sim->wave) {
            sim->wave->dump(i);
        }
    }
    sim->dut->rst = 0;
}

static void step_dut(SimState *sim) {
    sim->dut->clk = 0;
    sim->dut->eval();
    dump_wave(sim);

    sim->dut->clk = 1;
    sim->dut->eval();
    dump_wave(sim);
}

static void log_mtrace(const SimState *sim) {
#ifdef MTRACE
    if (sim->dut->mcommit_valid) {
        if (sim->dut->mcommit_wvalid) {
            mtrace_log("W addr=0x%08x data=0x%08x pc=0x%08x\n",
                       sim->dut->mcommit_addr,
                       sim->dut->mcommit_wdata,
                       sim->dut->mcommit_pc);
        } else {
            mtrace_log("R addr=0x%08x val=0x%08x pc=0x%08x\n",
                       sim->dut->mcommit_addr,
                       sim->dut->mcommit_rdata,
                       sim->dut->mcommit_pc);
        }
    }
#else
    (void)sim;
#endif
}

static bool is_difftest_mmio(uint32_t addr) {
    const uint32_t aligned_addr = addr & ~0x3u;
    return aligned_addr == 0x10000000u ||
           aligned_addr == 0x10000004u ||
           aligned_addr == 0x10000008u;
}

static void step_difftest(const SimState *sim) {
    if (difftest_is_enabled() && sim->dut->commit_valid) {
        if (sim->dut->mcommit_valid && is_difftest_mmio(sim->dut->mcommit_addr)) {
            difftest_set_skip_ref();
        }
        difftest_step(sim->dut->commit_pc, sim->dut->pc, sim->dut->regs_out);
    }
}

static bool handle_trap(SimState *sim) {
    if (!npc_has_trap()) {
        return false;
    }

    int trap_pc = npc_get_trap_pc();
    int trap_code = npc_get_trap_code();
    if (npc_trap_is_illegal()) {

        printf("npc: ILLEGAL INSTRUCTION at pc = 0x%08x\n", trap_pc);
        dump_regs();
        printf("iringbuf:\n");
        iringbuf_print(stdout, trap_pc);
        sim->exit_code = 1;
    } else if (sim->dut->regs_out[10] == 0) {
        printf("HIT GOOD TRAP at pc = 0x%08x\n", trap_pc);
        sim->exit_code = 0;
    } else {
        printf("npc: ABORT at pc = 0x%08x, code = %d\n",
               trap_pc, sim->dut->regs_out[10]);
        if (trap_code != 0) {
            printf("npc: trap code from DPI = %d\n", trap_code);
        }
        dump_regs();
        printf("iringbuf:\n");
        iringbuf_print(stdout, trap_pc);
        sim->exit_code = sim->dut->regs_out[10];
    }

    npc_clear_trap();
    return true;
}

static void run_simulation(SimState *sim) {
    while (!Verilated::gotFinish()) {
        device_timer_tick();
        sdb_poll();

        step_dut(sim);
        log_mtrace(sim);
        step_difftest(sim);

        sdb_after_step();
        check_watchpoints();

        if (handle_trap(sim)) {
            break;
        }
    }
}

static void close_sim(SimState *sim) {
    if (sim->wave) {
        sim->wave->close();
        delete sim->wave;
        sim->wave = nullptr;
    }

    trace_close();

    if (sim->dut) {
        sim->dut->final();
        delete sim->dut;
        sim->dut = nullptr;
        top = nullptr;
    }
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);

    SimArgs args;
    if (!parse_args(argc, argv, &args)) {
        return 1;
    }

    trace_set_elf(args.elf_path);
    sdb_init(argc, argv);

    init_rom(args.hex_path);

    SimState sim;
    sim.dut = new Vtop;
    top = sim.dut;

    init_difftest();

    if (args.wave_enabled || getenv("WAVE")) {
        init_wave(&sim);
    }
    reset_dut(&sim);
    run_simulation(&sim);
    close_sim(&sim);

    return sim.exit_code;
}
