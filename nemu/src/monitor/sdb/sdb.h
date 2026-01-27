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

#ifndef __SDB_H__
#define __SDB_H__
#ifdef CONFIG_WATCHPOINT
typedef struct watchpoint WP;
#endif

#include <common.h>
#ifdef CONFIG_WATCHPOINT
WP* new_wp_for_expr(const char *e);
void delete_wp(int no);
void info_wp();
void free_wp(WP *wp);
#endif

word_t expr(char *e, bool *success);

#endif
#ifdef CONFIG_WATCHPOINT
typedef struct watchpoint {
    int NO;
    struct watchpoint *next;
    char expr[256];   // 存表达式
    int value;        // 表达式求值结果
} WP;
#endif
