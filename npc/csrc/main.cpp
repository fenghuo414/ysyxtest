#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"   // FST格式
#include <stdio.h>

int main() {
    Verilated::traceEverOn(true);

    Vtop* top = new Vtop;
    VerilatedFstC* tfp = new VerilatedFstC;

    top->trace(tfp, 99);
    tfp->open("wave.fst");

    for (int t = 0; t < 20; t++) {
        top->a = rand() & 1;
        top->b = rand() & 1;

        top->eval();
        tfp->dump(t);   // 记录第 t 个时间点
    }

    tfp->close();
}
