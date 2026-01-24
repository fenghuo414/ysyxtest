#include <nvboard.h>
#include "Vtop.h"

static Vtop dut;

// 绑定端口，使用 NVBoard 官方模板
void nvboard_bind_all_pins(Vtop* top) {
    nvboard_bind_pin(&top->VGA_VSYNC, 1, VGA_VSYNC);
    nvboard_bind_pin(&top->VGA_HSYNC, 1, VGA_HSYNC);
    nvboard_bind_pin(&top->VGA_BLANK_N, 1, VGA_BLANK_N);

    nvboard_bind_pin(&top->VGA_R, 8, VGA_R7,VGA_R6,VGA_R5,VGA_R4,VGA_R3,VGA_R2,VGA_R1,VGA_R0);
    nvboard_bind_pin(&top->VGA_G, 8, VGA_G7,VGA_G6,VGA_G5,VGA_G4,VGA_G3,VGA_G2,VGA_G1,VGA_G0);
    nvboard_bind_pin(&top->VGA_B, 8, VGA_B7,VGA_B6,VGA_B5,VGA_B4,VGA_B3,VGA_B2,VGA_B1,VGA_B0);
}

// 单周期刷新
static void single_cycle() {
    dut.eval();
}

int main() {
    nvboard_init();
    nvboard_bind_all_pins(&dut);

    while(1) {
        nvboard_update();
        single_cycle();
    }
}
