#include <nvboard.h>
#include "Vtop.h"   

static Vtop dut;  

void nvboard_bind_all_pins(Vtop* top) {
    // 输入绑定
    nvboard_bind_pin(&top->a, 8, SW7, SW6, SW5, SW4, SW3, SW2, SW1, SW0);
    nvboard_bind_pin(&top->en, 1, SW8);

    // 输出绑定
    nvboard_bind_pin(&top->b, 4, LD3,LD2, LD1, LD0);  // b[2:0] 显示在 LD2~LD0
    nvboard_bind_pin(&top->c, 1, LD4);  
    nvboard_bind_pin(&top->seg0, 7, SEG0A, SEG0B, SEG0C, SEG0D, SEG0E, SEG0F, SEG0G);          // valid 指示灯
}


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
