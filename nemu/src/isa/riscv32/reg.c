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

#include <isa.h>
#include "local-include/reg.h"

const char *regs[] = {
  "$0", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
  "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
  "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
  "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

void isa_reg_display() {
  for (int i = 0; i < 32; i++) {
    printf("%-4s = 0x%08x\n", regs[i], cpu.gpr[i]);
  }
}

word_t isa_reg_str2val(const char *s, bool *success) {
//  printf("isa_reg_str2val called with '%s'\n", s); 
    if (strcmp(s, "pc") == 0) { 
        *success = true; 
        return cpu.pc;
    }

    // 支持 x0~x31
    for (int i = 0; i < 32; i++) {
        char xname[4];
        sprintf(xname, "x%d", i);
        if (strcmp(s, xname) == 0) {
            *success = true; 
            return cpu.gpr[i];
        }
    }

    // 支持 t0~t6
    if (strcmp(s, "t0") == 0) { *success = true; return cpu.gpr[5]; }
    if (strcmp(s, "t1") == 0) { *success = true; return cpu.gpr[6]; }
    if (strcmp(s, "t2") == 0) { *success = true; return cpu.gpr[7]; }
    if (strcmp(s, "t3") == 0) { *success = true; return cpu.gpr[28]; }
    if (strcmp(s, "t4") == 0) { *success = true; return cpu.gpr[29]; }
    if (strcmp(s, "t5") == 0) { *success = true; return cpu.gpr[30]; }
    if (strcmp(s, "t6") == 0) { *success = true; return cpu.gpr[31]; }

    *success = false;
    return 0;
}



