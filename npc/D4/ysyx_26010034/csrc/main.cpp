#include "VysyxSoCFull.h"
#include "verilated.h"
#include "verilated_fst_c.h"

#ifdef NVBOARD
#include <nvboard.h>
#endif
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>

#include "monitor/trace.h"
#include "monitor/iringbuf.h"
#include "difftest.h"
using SimTop = VysyxSoCFull;
#ifdef NVBOARD
void nvboard_bind_all_pins(SimTop *top);
#endif

extern "C" void init_mrom(const char *filename);
extern "C" void init_flash(const char *filename);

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
extern "C" uint32_t npc_get_pc(void);
extern "C" uint32_t npc_get_reg(int idx);
extern "C" int npc_take_commit(
    uint32_t *pc,
    uint32_t *npc,
    uint32_t *regs,
    int *skip_ref
);


static SimTop *top = nullptr;

struct SimArgs {
    const char *mrom_path = nullptr;
    const char *elf_path = nullptr;
    bool wave_enabled = false;
};

struct SimState {
    SimTop *dut = nullptr;
    VerilatedFstC *wave = nullptr;
    uint64_t time = 10;
    int exit_code = 0;
};

static void init_difftest_ref(void) {
    const char *ref_so = getenv("REF_SO");

    if (ref_so == nullptr ||
        ref_so[0] == '\0') {
        return;
    }

    difftest_init(ref_so, 0);

    if (!difftest_is_enabled()) {
        fprintf(
            stderr,
            "difftest: initialization failed\n"
        );
    }
}
static bool parse_args(int argc, char **argv, SimArgs *args) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mrom") == 0) {
            if (i + 1 >= argc) {
                std::cerr
                    << "--mrom requires a BIN filename\n";
                return false;
            }

            args->mrom_path = argv[++i];
            continue;
        }

        if (strncmp(argv[i], "--mrom=", 7) == 0) {
            args->mrom_path = argv[i] + 7;
            continue;
        }

        if (strcmp(argv[i], "--elf") == 0) {
            if (i + 1 >= argc) {
                std::cerr
                    << "--elf requires an ELF filename\n";
                return false;
            }

            args->elf_path = argv[++i];
            continue;
        }

        if (strncmp(argv[i], "--elf=", 6) == 0) {
            args->elf_path = argv[i] + 6;
            continue;
        }

        if (strcmp(argv[i], "--wave") == 0 ||
            strcmp(argv[i], "--trace") == 0) {
            args->wave_enabled = true;
            continue;
        }

    }

    if (args->mrom_path == nullptr) {
        std::cerr
            << "Usage: " << argv[0]
            << " --mrom program.bin"
            << " [--elf program.elf]"
            << " [--wave]"
            << " [-b]\n";

        return false;
    }

    return true;
}

static void dump_regs(void) {
    for (int i = 0; i < NPC_GPR_NUM; i++) {
        printf("x%-2d = 0x%08x%s", i, npc_get_reg(i),
               ((i + 1) % 4 == 0) ? "\n" : "  ");
    }
}

static void init_wave(SimState *sim) {
    Verilated::traceEverOn(true);

    sim->wave = new VerilatedFstC;
    sim->dut->trace(sim->wave, 99);
    sim->wave->open("wave.fst");
}

static void dump_wave(SimState *sim) {
    if (sim->wave != nullptr) {
        sim->wave->dump(sim->time++);
    }
}

static void reset_dut(SimState *sim) {
    sim->dut->clock = 0;
    sim->dut->reset = 1;

#ifndef NVBOARD
    sim->dut->externalPins_gpio_in = 0;

    sim->dut->externalPins_ps2_clk = 1;
    sim->dut->externalPins_ps2_data = 1;
    sim->dut->externalPins_uart_rx = 1;
#else

    nvboard_update();
#endif

    for (int i = 0; i < 15; i++) {
        sim->dut->clock = 0;
        sim->dut->eval();
        dump_wave(sim);

        sim->dut->clock = 1;
        sim->dut->eval();
        dump_wave(sim);
    }

    sim->dut->reset = 0;
}

static void step_dut(SimState *sim) {
    sim->dut->clock = 0;
    sim->dut->eval();
    dump_wave(sim);

    sim->dut->clock = 1;
    sim->dut->eval();
    dump_wave(sim);
}

static void process_difftest_commit(void) {
    uint32_t pc = 0;
    uint32_t npc = 0;
    uint32_t regs[NPC_GPR_NUM] = {};
    int skip_ref = 0;

    while (npc_take_commit(&pc, &npc, regs, &skip_ref)) {
        if (skip_ref) {
            difftest_set_skip_ref();
        }
        difftest_step(pc, npc, regs);
    }
}

static bool handle_trap(SimState *sim) {
    if (!npc_has_trap()) {
        return false;
    }

    int trap_pc = npc_get_trap_pc();
    int trap_code = npc_get_trap_code();

    if (npc_trap_is_illegal()) {
        printf(
            "npc: ILLEGAL INSTRUCTION at pc = 0x%08x\n",
            trap_pc
        );

        dump_regs();

        printf("iringbuf:\n");
        iringbuf_print(stdout, static_cast<uint32_t>(trap_pc));

        sim->exit_code = 1;
    }
    else if (trap_code == 0) {
        printf(
            "HIT GOOD TRAP at pc = 0x%08x\n",
            trap_pc
        );

        sim->exit_code = 0;
    }
    else {
        printf(
            "npc: ABORT at pc = 0x%08x, code = %d\n",
            trap_pc,
            trap_code
        );

        printf(
            "npc: trap code from DPI = %d\n",
            trap_code
        );

        dump_regs();

        printf("iringbuf:\n");
        iringbuf_print(stdout, static_cast<uint32_t>(trap_pc));

        sim->exit_code = trap_code;
    }

    npc_clear_trap();

    return true;
}

static void run_simulation(SimState *sim) {
    while (!Verilated::gotFinish()) {
        device_timer_tick();

        sdb_poll();
        
        #ifdef NVBOARD
            nvboard_update();
        #endif
        step_dut(sim);

        process_difftest_commit();

        sdb_after_step();
        check_watchpoints();

        if (handle_trap(sim)) {
            break;
        }
    }
}

static void close_sim(SimState *sim) {
    if (sim->wave != nullptr) {
        sim->wave->close();

        delete sim->wave;
        sim->wave = nullptr;
    }
    #ifdef NVBOARD
    nvboard_quit();
    #endif
    trace_close();

    if (sim->dut != nullptr) {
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


    init_flash(args.mrom_path);
    
    init_difftest_ref();
    
    SimState sim;

    sim.dut = new SimTop;
    top = sim.dut;
    #ifdef NVBOARD
    nvboard_bind_all_pins(sim.dut);
    nvboard_init();
    #endif

    if (args.wave_enabled || getenv("WAVE") != nullptr) {
        init_wave(&sim);
    }

    reset_dut(&sim);
    run_simulation(&sim);
    close_sim(&sim);

    return sim.exit_code;
}
