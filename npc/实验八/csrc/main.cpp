#include <nvboard.h>
#include "Vtop.h"   // 顶层 Verilog VGA 模块

static Vtop dut;  // 实例化顶层模块

// 绑定 NVBoard 所有端口
void nvboard_bind_all_pins(Vtop* top) {
    // VGA 输出端口
    nvboard_bind_pin(&top->VGA_R, 8,
                     VGA_R7, VGA_R6, VGA_R5, VGA_R4, VGA_R3, VGA_R2, VGA_R1, VGA_R0);

    nvboard_bind_pin(&top->VGA_G, 8,
                     VGA_G7, VGA_G6, VGA_G5, VGA_G4, VGA_G3, VGA_G2, VGA_G1, VGA_G0);

    nvboard_bind_pin(&top->VGA_B, 8,
                     VGA_B7, VGA_B6, VGA_B5, VGA_B4, VGA_B3, VGA_B2, VGA_B1, VGA_B0);

    // VGA 同步信号
    nvboard_bind_pin(&top->VGA_HSYNC, 1, VGA_HSYNC);
    nvboard_bind_pin(&top->VGA_VSYNC, 1, VGA_VSYNC);

    // VGA_BLANK_N 信号
    nvboard_bind_pin(&top->VGA_BLANK_N, 1, VGA_BLANK_N);

    // 按键和开关可以随便绑定，如果不使用可以注释掉
    nvboard_bind_pin(&top->sw, 16, SW0, SW1, SW2, SW3, SW4, SW5, SW6, SW7,
                                    SW8, SW9, SW10, SW11, SW12, SW13, SW14, SW15);

    nvboard_bind_pin(&top->btn, 5, BTNL, BTNU, BTNC, BTND, BTNR);

    // LED 输出
    nvboard_bind_pin(&top->ledr, 16, LD0, LD1, LD2, LD3, LD4, LD5, LD6, LD7,
                                     LD8, LD9, LD10, LD11, LD12, LD13, LD14, LD15);
}

// 单周期组合逻辑刷新
static void single_cycle() {
    dut.eval();
}

int main() {
    nvboard_init();               // 初始化 NVBoard
    nvboard_bind_all_pins(&dut);  // 绑定顶层 VGA 模块端口

    while (1) {
        nvboard_update();         // NVBoard 更新输入/输出
        single_cycle();           // 执行顶层逻辑
    }
}
