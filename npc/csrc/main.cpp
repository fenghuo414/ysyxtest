#include <nvboard.h>
#include <nvboard_vga.h>
#include <verilated.h>
#include "Vtop.h"

static Vtop dut;

int main() {
    nvboard_bind_all_pins(&dut);
    nvboard_init();

    while (1) {
        dut.eval();
        nvboard_update();
    }
}
