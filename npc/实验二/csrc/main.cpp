#include <nvboard.h>
#include "Vtop.h"   // 顶层 Verilog 模块

static Vtop dut;  // 实例化模块

void nvboard_bind_all_pins(Vtop* top) {
    // 输入绑定
    nvboard_bind_pin(&top->a, 8, SW7, SW6, SW5, SW4, SW3, SW2, SW1, SW0);
    nvboard_bind_pin(&top->en, 1, SW8);

    // 输出绑定
    nvboard_bind_pin(&top->b, 4, LD3,LD2, LD1, LD0);  // b[2:0] 显示在 LD2~LD0
    nvboard_bind_pin(&top->c, 1, LD4);  
    nvboard_bind_pin(&top->seg0, 7, SEG0A, SEG0B, SEG0C, SEG0D, SEG0E, SEG0F, SEG0G);          // valid 指示灯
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
