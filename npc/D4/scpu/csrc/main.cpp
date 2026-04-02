#include "Vtop.h"
#include "verilated.h"
#include <iostream>
#include <cstdint>
#include "verilated_fst_c.h"
#include <cstdio>
#include <cstring>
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
extern "C" void npc_clear_trap(void);

static Vtop* top = nullptr;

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

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);

    const char *hex_path = nullptr;
    const char *elf_path = nullptr;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--elf") == 0) {
            if (i + 1 < argc) {
                elf_path = argv[++i];
            }
            continue;
        }
        if (strncmp(argv[i], "--elf=", 6) == 0) {
            elf_path = argv[i] + 6;
            continue;
        }
        if (!hex_path && argv[i][0] != '-') {
            hex_path = argv[i];
        }
    }

    const char *ref_so = getenv("REF_SO");
    bool difftest_on = (ref_so != nullptr);

    if (!hex_path) {
        std::cerr << "Usage: " << argv[0] << " program.hex [--elf program.elf]\n";
        return 1;
    }

    trace_set_elf(elf_path);
   
    if (sdb_init) sdb_init(argc, argv);
   
    init_rom(hex_path); 

    top = new Vtop;
    if (difftest_on) {
        difftest_init(ref_so, 0);
        if (!difftest_is_enabled()) {
            fprintf(stderr, "difftest: disabled (missing ref so). Use --ref <path> or set REF_SO.\n");
        }
    }
    VerilatedFstC* tfp = nullptr;

    top->clk = 0;
    top->rst = 1;

    Verilated::traceEverOn(true);
    tfp = new VerilatedFstC;
    top->trace(tfp, 99); 
    tfp->open("wave.fst");

    for(int i = 0; i < 10; i++){
        top->clk = 0; top->eval();
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(i); 
    }
    top->rst = 0;

    uint64_t time = 10;
    int sim_exit_code = 0;
    while(!Verilated::gotFinish()) {
        device_timer_tick();
        if (sdb_poll) sdb_poll();
        uint32_t pc_before = top->pc;
        top->clk = 0; top->eval();
        if(tfp) tfp->dump(time++);
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(time++);
#ifdef MTRACE
        if (top->mcommit_valid) {
            if (top->mcommit_wen) {
                mtrace_log("W addr=0x%08x data=0x%08x pc=0x%08x\n",
                           top->mcommit_addr,
                           top->mcommit_wdata,
                           top->mcommit_pc);
            } else {
                mtrace_log("R addr=0x%08x val=0x%08x pc=0x%08x\n",
                           top->mcommit_addr,
                           top->mcommit_rdata,
                           top->mcommit_pc);
            }
        }
#endif
        if (difftest_is_enabled()) {
            difftest_step(pc_before, top->pc, top->regs_out);
        }
            if (sdb_after_step) sdb_after_step();
            if (check_watchpoints) check_watchpoints();

        if (npc_has_trap()) {
            int trap_pc = npc_get_trap_pc();
            int trap_code = npc_get_trap_code();
            if(top->regs_out[10] == 0) {  
                printf("HIT GOOD TRAP at pc = 0x%08x\n", trap_pc);
                sim_exit_code = 0;
            } else {
                printf("npc: ABORT at pc = 0x%08x, code = %d\n",
                       trap_pc, top->regs_out[10]);
                if (trap_code != 0) {
                    printf("npc: trap code from DPI = %d\n", trap_code);
                }
                dump_regs();
                printf("iringbuf:\n");
                iringbuf_print(stdout, trap_pc);
                sim_exit_code = top->regs_out[10] ? top->regs_out[10] : 1;
            }
            npc_clear_trap();
            break;
        }

    }

    if(tfp) tfp->close();
    trace_close();
    top->final();
    delete top;
    return sim_exit_code;
}
