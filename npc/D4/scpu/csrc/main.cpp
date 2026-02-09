#include "Vtop.h"
#include "verilated.h"
#include <iostream>
#include <cstdint>
#include "verilated_fst_c.h"
#include <cstdio>


extern void init_rom(const char *filename);


extern "C" uint32_t get_mem_top();

extern "C" void sdb_init(int argc, char **argv) __attribute__((weak));
extern "C" void sdb_poll(void) __attribute__((weak));
extern "C" void sdb_after_step(void) __attribute__((weak));
extern "C" void device_timer_tick(void);
extern "C" void check_watchpoints(void) __attribute__((weak));

static Vtop* top = nullptr;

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

    if(argc < 2) {
        std::cerr << "Usage: " << argv[0] << " program.hex\n";
        return 1;
    }
    if (sdb_init) sdb_init(argc, argv);
   
    init_rom(argv[1]); 

    
    top = new Vtop;
    VerilatedFstC* tfp = nullptr;

    top->clk = 0;
    top->rst = 1;


    Verilated::traceEverOn(true);
    tfp = new VerilatedFstC;
    top->trace(tfp, 99); 
    tfp->open("wave.fst");

 
    for(int i = 0; i < 2; i++){
        top->clk = 0; top->eval();
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(i); 
    }
    top->rst = 0;

 

    
    uint64_t time = 2; 
    while(!Verilated::gotFinish()) {
        device_timer_tick();
        if (sdb_poll) sdb_poll();
        top->clk = 0; top->eval();
        if(tfp) tfp->dump(time++);
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(time++);
            if (sdb_after_step) sdb_after_step();
            if (check_watchpoints) check_watchpoints();
      
        if(top->halt_flag) {
            if(top->regs_out[10] == 0) {  // a0 = x10
                printf("HIT GOOD TRAP at pc = 0x%08x\n", top->pc);
            } else {
                printf("HIT BAD TRAP at pc = 0x%08x, code = %d\n",
                       top->pc, top->regs_out[10]);
            }
            break;
        }

    }

    if(tfp) tfp->close();
    top->final();
    delete top;
    return 0;
}
