#include "Vtop.h"
#include "verilated.h"
#include <iostream>
#include <cstdint>

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);

    Vtop* top = new Vtop;

    top->clk = 0;
    top->rst = 1;

    int cycles = 0;

    for (int i = 0; i < 2; i++) {
        top->clk = 0; top->eval();
        top->clk = 1; top->eval();
    }
    top->rst = 0; 
    for (cycles = 0; cycles < 10; cycles++) {
        printf("pc = 0x%08x\n",  top->pc  ); 
        printf("retunrn1 = 0x%08x\n",  top->return1  ); 
        printf("data = 0x%08x\n",  top->data  ); 
        printf("imm = 0x%08x\n",  top->imm  ); 
        printf("rd1 = 0x%08x\n",  top->rd1  ); 
        printf("we = %d\n",  top->we  ); 
        printf("rd = 0x%08x\n",  top->rd  ); 
          for (int i = 0; i < 16; i++) {
        printf("               x%d = 0x%08x\n", i, top->regs_out[i]);
         } 
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
              
    }
   


    top->final();
    delete top;
    return 0;
}
