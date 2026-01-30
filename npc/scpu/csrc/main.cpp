#include <nvboard.h>
#include "Vtop.h"

static Vtop dut;

// 绑定所有 VGA 端口（注意位序：高位先绑定）
void nvboard_bind_all_pins(Vtop* top) {
 
    // Direct bindings following the example (no conditional macros)
    nvboard_bind_pin(&top->clk, 1, BTNC);
    nvboard_bind_pin(&top->rst, 1, BTNU);
    nvboard_bind_pin(&top->out_value, 8, LD7, LD6, LD5, LD4, LD3, LD2, LD1, LD0);
    nvboard_bind_pin(&top->seg_low, 7, SEG0A, SEG0B, SEG0C, SEG0D, SEG0E, SEG0F, SEG0G);
    nvboard_bind_pin(&top->seg_high, 7, SEG1A, SEG1B, SEG1C, SEG1D, SEG1E, SEG1F, SEG1G);


}

static void single_cycle() {
   // dut.clk = 0;
   // dut.eval();
   // dut.clk = 1; 
    dut.eval();
}

//static void reset_n(int n) {
  //  dut.rst = 1;
//    while (n-- > 0) single_cycle();
  //  dut.rst = 0;
//}

int main() {
    
    nvboard_init();
    nvboard_bind_all_pins(&dut);
    // 先复位若干周期，确保内部状态初始化
   // reset_n(10);

    while (1) {
        nvboard_update();
        single_cycle();
    }
}
