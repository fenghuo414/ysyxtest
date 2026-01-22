#include <nvboard.h>
#include "Vtop.h"
#include <SDL2/SDL.h>

static Vtop dut;

// 绑定顶层模块端口到 NVBoard
extern void nvboard_bind_all_pins(Vtop* top);

// 单周期时钟
static void single_cycle() {
    dut.clk = 0; dut.eval();
    nvboard_update();    // 更新 GUI 并处理事件
    dut.clk = 1; dut.eval();
    nvboard_update();
}

// 复位 n 个周期
static void reset(int n) {
    dut.rst = 1;
    while(n-- > 0) single_cycle();
    dut.rst = 0;
    dut.eval();
    nvboard_update();
}

int main() {
    // 绑定端口
    nvboard_bind_all_pins(&dut);
    // 初始化 NVBoard GUI
    nvboard_init();
    // 复位 10 个周期
    reset(10);

    // 主循环
    while(1) {
        single_cycle();       // 时钟翻转并更新 GUI
        SDL_Delay(16);        // 延时 ~60fps，保证按钮可以响应
    }

    return 0;
}