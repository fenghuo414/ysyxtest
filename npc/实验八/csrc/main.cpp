#include <nvboard.h>
#include "Vtop.h"

static Vtop dut;

// 绑定所有 VGA 端口
void nvboard_bind_all_pins(Vtop* top) {
    nvboard_bind_pin(&top->VGA_R, 8, VGA_R0,VGA_R1,VGA_R2,VGA_R3,VGA_R4,VGA_R5,VGA_R6,VGA_R7);
    nvboard_bind_pin(&top->VGA_G, 8, VGA_G0,VGA_G1,VGA_G2,VGA_G3,VGA_G4,VGA_G5,VGA_G6,VGA_G7);
    nvboard_bind_pin(&top->VGA_B, 8, VGA_B0,VGA_B1,VGA_B2,VGA_B3,VGA_B4,VGA_B5,VGA_B6,VGA_B7);
    nvboard_bind_pin(&top->VGA_HSYNC, 1, VGA_HSYNC);
    nvboard_bind_pin(&top->VGA_VSYNC, 1, VGA_VSYNC);
    nvboard_bind_pin(&top->VGA_BLANK_N, 1, VGA_BLANK_N);
}

int main() {
    nvboard_init();
    nvboard_bind_all_pins(&dut);

    // 初始化时钟与复位
    dut.clk = 0;
    dut.rst = 1;
    dut.eval();
    dut.rst = 0;
    dut.eval();

    while (1) {
        nvboard_update();

        // 模拟像素时钟：产生一个完整的低->高上升沿周期
        dut.clk = 0;
        dut.eval();

        dut.clk = 1;
        dut.eval();
    }
}
