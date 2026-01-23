#include <nvboard.h>
#include "Vtop.h"

static Vtop dut;

void nvboard_bind_all_pins(Vtop* top) {
    nvboard_bind_pin(&top->LD0, 1, LD0);
    nvboard_bind_pin(&top->LD1, 1, LD1);
    nvboard_bind_pin(&top->LD2, 1, LD2);
    nvboard_bind_pin(&top->LD3, 1, LD3);
    nvboard_bind_pin(&top->LD4, 1, LD4);
    nvboard_bind_pin(&top->LD5, 1, LD5);
    nvboard_bind_pin(&top->LD6, 1, LD6);
    nvboard_bind_pin(&top->LD7, 1, LD7);
}



static void single_cycle() {
    dut.clk = 0; dut.eval();
    dut.clk = 1; dut.eval();
}

static void reset(int n) {
    dut.rst = 1;
    while(n-- > 0) single_cycle();
    dut.rst = 0;
}

int main() {
    nvboard_bind_all_pins(&dut);
    nvboard_init();
    reset(10);

    while(1) {
        nvboard_update();
        single_cycle();
    }
}
