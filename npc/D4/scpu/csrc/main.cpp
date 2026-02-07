#include "Vtop.h"
#include "verilated.h"
#include <iostream>
#include <cstdint>
#include "verilated_fst_c.h"


extern void init_rom(const char *filename);


extern "C" uint32_t get_mem_top();

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);

    if(argc < 2) {
        std::cerr << "Usage: " << argv[0] << " program.hex\n";
        return 1;
    }

   
    init_rom(argv[1]); 

    
    Vtop* top = new Vtop;
    VerilatedFstC* tfp = nullptr;

    top->clk = 0;
    top->rst = 1;

    // 打开 FST 波形
    Verilated::traceEverOn(true);
    tfp = new VerilatedFstC;
    top->trace(tfp, 99); // trace 全部层次
    tfp->open("wave.fst");

    // reset 2 个周期
    for(int i = 0; i < 2; i++){
        top->clk = 0; top->eval();
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(i); // dump reset 周期波形
    }
    top->rst = 0;

 

    // 主循环
    uint64_t time = 2; // 时间计数，从 reset 后开始
    while(!Verilated::gotFinish()) {
        top->clk = 0; top->eval();
        if(tfp) tfp->dump(time++);
        top->clk = 1; top->eval();
        if(tfp) tfp->dump(time++);

        // 检查 halt_flag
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
