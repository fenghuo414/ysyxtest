#include <verilated.h>
#include "Vtop.h"
#include <nvboard.h>

static Vtop dut;

int main(int argc, char** argv) {
    nvboard_bind_all_pins(&dut);
    nvboard_init();

    while (1) {
        dut.eval();
        nvboard_update();
    }
}
