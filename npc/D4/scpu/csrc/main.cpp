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
    for (cycles = 0; cycles < 5; cycles++) {
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
        std::cout << "Cycle " << cycles
                  << " PC = " << top->pc
                  << " x1 = " << top->x1
                  << std::endl;
    }
    top->final();
    delete top;
    return 0;
}
