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
void cpu_exec(uint64_t n) { // 改成 int64_t，可以传 -1 表示无限执行
    Decode s;
    g_print_step = (n > 0 && n < MAX_INST_TO_PRINT);  // 单步模式判断

    if (n < 0) {
        // ------------------------------
        // 无限执行模式（c 命令）
        // ------------------------------
        while (nemu_state.state == NEMU_RUNNING) {
            s.pc   = cpu.pc;
            s.snpc = cpu.pc;
            isa_exec_once(&s);
            cpu.pc = s.dnpc;
            g_nr_guest_inst++;

            // 单步打印
            if (g_print_step) {
#ifdef CONFIG_ITRACE
                printf("[ITRACE] PC=0x%08x instr=0x%08x\n", s.pc, s.isa.inst);
#endif
            }

#ifdef CONFIG_WATCHPOINT
            check_watchpoints();
            if (nemu_state.state != NEMU_RUNNING) break;
#endif

#ifdef CONFIG_DIFFTEST
            difftest_step(s.pc, s.dnpc);
#endif

#ifdef CONFIG_DEVICE
            device_update();
#endif
        }
    } else {
        // ------------------------------
        // 执行 n 条指令模式（si 命令）
        // ------------------------------
        for (; n > 0; n--) {
            // PC 越界检查
            if (cpu.pc < RESET_VECTOR || cpu.pc >= RESET_VECTOR + g_img_size) {
                printf("[CPU] PC out of valid memory! PC = 0x%08x\n", cpu.pc);
                nemu_state.state = NEMU_STOP;
                break;
            }

            s.pc   = cpu.pc;
            s.snpc = cpu.pc;
            isa_exec_once(&s);
            cpu.pc = s.dnpc;
            g_nr_guest_inst++;

            // 单步打印
            if (g_print_step) {
#ifdef CONFIG_ITRACE
                printf("[ITRACE] PC=0x%08x instr=0x%08x\n", s.pc, s.isa.inst);
#endif
            }

#ifdef CONFIG_WATCHPOINT
            check_watchpoints();
            if (nemu_state.state != NEMU_RUNNING) break;
#endif

#ifdef CONFIG_DIFFTEST
            difftest_step(s.pc, s.dnpc);
#endif

#ifdef CONFIG_DEVICE
            device_update();
#endif
        }
    }

    // ------------------------------
    // 更新 CPU 状态输出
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
    // CPU 执行时间统计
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
