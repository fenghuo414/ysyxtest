/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/
#ifdef CONFIG_WATCHPOINT
#define RESET_VECTOR 0x80000000
extern long g_img_size;
#pragma message("WATCHPOINT ENABLED")
#include "../../monitor/sdb/sdb.h"   // WP、check_watchpoints 声明
#endif

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <locale.h>
#include <isa.h>        // RESET_VECTOR 定义

#define MAX_INST_TO_PRINT 10

CPU_state cpu = {};
uint64_t g_nr_guest_inst = 0;
static uint64_t g_timer = 0; // us
static bool g_print_step = false;

void device_update();

/* ---------------------------
 * CPU 执行函数
 * 可单步执行或连续执行
 * --------------------------- */
void cpu_exec(uint64_t n) {
    Decode s;
    g_print_step = (n < MAX_INST_TO_PRINT);  // 单步模式判断

    for (; n > 0; n--) {
        // ------------------------------
        // 1️⃣ 检查 PC 越界
        // ------------------------------
        if (cpu.pc < RESET_VECTOR || cpu.pc >= RESET_VECTOR + g_img_size) {
            printf("[CPU] PC out of valid memory! PC = 0x%08x\n", cpu.pc);
            nemu_state.state = NEMU_STOP;
            break;  // break 而不是 return，确保循环结束后能正确统计
        }

        // ------------------------------
        // 2️⃣ 执行一条指令
        // ------------------------------
        s.pc   = cpu.pc;
        s.snpc = cpu.pc;
        isa_exec_once(&s);      // 真正执行指令
        cpu.pc = s.dnpc;
        g_nr_guest_inst++;

        // ------------------------------
        // 3️⃣ 单步打印（可选）
        // ------------------------------
        if (g_print_step) {
#ifdef CONFIG_ITRACE
            printf("[ITRACE] PC=0x%08x instr=0x%08x\n",
                   s.pc, s.isa.inst);
#endif
        }

        // ------------------------------
        // 4️⃣ watchpoint（可选）
        // ------------------------------
#ifdef CONFIG_WATCHPOINT
        check_watchpoints();
        if (nemu_state.state != NEMU_RUNNING) break; // 只退出循环，不直接 return
#endif

        // ------------------------------
        // 5️⃣ difftest 对比（可选）
        // ------------------------------
#ifdef CONFIG_DIFFTEST
        difftest_step(s.pc, s.dnpc);
#endif

        // ------------------------------
        // 6️⃣ 设备更新（可选）
        // ------------------------------
#ifdef CONFIG_DEVICE
        device_update();
#endif
    }

    // ------------------------------
    // 7️⃣ 根据 CPU 状态输出信息
    // ------------------------------
    switch (nemu_state.state) {
        case NEMU_END:
        case NEMU_ABORT:
        case NEMU_QUIT:
            printf("Program execution ended.\n");
            break;
        default:
            nemu_state.state = NEMU_RUNNING;
    }

    // ------------------------------
    // 8️⃣ CPU 执行时间统计
    // ------------------------------
    uint64_t timer_start = get_time();
    uint64_t timer_end   = get_time();
    g_timer += timer_end - timer_start;
}


/* ---------------------------
 * 打印 CPU 信息与统计
 * --------------------------- */
static void statistic() {
    IFNDEF(CONFIG_TARGET_AM, setlocale(LC_NUMERIC, ""));
#define NUMBERIC_FMT MUXDEF(CONFIG_TARGET_AM, "%", "%'") PRIu64
    Log("host time spent = " NUMBERIC_FMT " us", g_timer);
    Log("total guest instructions = " NUMBERIC_FMT, g_nr_guest_inst);
    if (g_timer > 0)
        Log("simulation frequency = " NUMBERIC_FMT " inst/s",
            g_nr_guest_inst * 1000000 / g_timer);
    else
        Log("Finish running in less than 1 us and can not calculate the simulation frequency");
}

void assert_fail_msg() {
    isa_reg_display();
    statistic();
}
