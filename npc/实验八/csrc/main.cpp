#include <nvboard.h>
#include "Vtop.h"

static Vtop dut;

// 绑定所有 VGA 端口（注意位序：高位先绑定）
void nvboard_bind_all_pins(Vtop* top) {
    nvboard_bind_pin(&top->VGA_R, 8, VGA_R7, VGA_R6, VGA_R5, VGA_R4, VGA_R3, VGA_R2, VGA_R1, VGA_R0);
    nvboard_bind_pin(&top->VGA_G, 8, VGA_G7, VGA_G6, VGA_G5, VGA_G4, VGA_G3, VGA_G2, VGA_G1, VGA_G0);
    nvboard_bind_pin(&top->VGA_B, 8, VGA_B7, VGA_B6, VGA_B5, VGA_B4, VGA_B3, VGA_B2, VGA_B1, VGA_B0);
    nvboard_bind_pin(&top->VGA_HSYNC, 1, VGA_HSYNC);
    nvboard_bind_pin(&top->VGA_VSYNC, 1, VGA_VSYNC);
    nvboard_bind_pin(&top->VGA_BLANK_N, 1, VGA_BLANK_N);
}

static void single_cycle() {
    dut.clk = 0; dut.eval();
    dut.clk = 1; dut.eval();
}

static void reset_n(int n) {
    dut.rst = 1;
    while (n-- > 0) single_cycle();
    dut.rst = 0;
}

int main() {
    nvboard_bind_all_pins(&dut);
    nvboard_init();

    // 先复位若干周期，确保内部状态初始化
    reset_n(10);

    while (1) {
        nvboard_update();
        single_cycle();
    }
}
