#include <verilated.h>
#include "Vtop.h"
#include <nvboard.h>

static Vtop dut;

int main(int argc, char** argv) {
    nvboard_init(&dut);

    while (1) {
        dut.eval();
        nvboard_update();
    }
}
