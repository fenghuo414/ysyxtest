#include <nvboard.h>
#include "Vtop.h"   

static Vtop dut;  /

void nvboard_bind_all_pins(Vtop* top) {
    // 输入绑定
    nvboard_bind_pin(&top->a, 4,  SW3, SW2, SW1, SW0);
    nvboard_bind_pin(&top->b, 4, SW7, SW6, SW5, SW4);
    nvboard_bind_pin(&top->choose, 3, SW15, SW14, SW13);

    // 输出绑定
    nvboard_bind_pin(&top->out, 5, LD4,LD3,LD2, LD1, LD0);  // b[2:0] 显示在 LD2~LD0
    nvboard_bind_pin(&top->overflow, 1, LD5);  
}

// 组合逻辑
static void single_cycle() {
    dut.eval();
}

int main() {
    nvboard_init();             
    nvboard_bind_all_pins(&dut);  /

    while(1) {
        nvboard_update();      
        single_cycle();           
    }
}
