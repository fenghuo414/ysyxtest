#include <nvboard.h>
#include "Vtop.h"   // 顶层 Verilog 模块

static Vtop dut;  // 实例化模块

void nvboard_bind_all_pins(Vtop* top) {
    // 输入绑定
    nvboard_bind_pin(&top->clk, 1, BTNC);
    nvboard_bind_pin(&top->rst, 1, BTNU);

    // 输出绑定
    nvboard_bind_pin(&top->out, 8, LD7,LD6,LD5,LD4,LD3,LD2,LD1,LD0); 
    nvboard_bind_pin(&top->seg0, 7, SEG0A, SEG0B, SEG0C, SEG0D, SEG0E, SEG0F, SEG0G);
    nvboard_bind_pin(&top->seg1, 7, SEG1A, SEG1B, SEG1C, SEG1D, SEG1E, SEG1F, SEG1G); // b[2:0] 显示在 LD2~LD0
}

// 组合逻辑，无时序 clk
static void single_cycle() {
    dut.eval();
}

int main() {
    nvboard_init();               // 初始化 NVBoard
    nvboard_bind_all_pins(&dut);  // 绑定端口

    while(1) {
        nvboard_update();         // 读取 SW，刷新 LED
        single_cycle();           // 组合逻辑刷新
    }
}
