#ifndef __SDB_H__
#define __SDB_H__
#include <common.h>

#include <stdint.h>
#include <stdbool.h>

#ifdef CONFIG_WATCHPOINT

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* watchpoint 结构体 */
typedef struct watchpoint {
    int NO;                 // 编号
    char expr[128];         // 表达式
    int32_t value;          // 上一次的值
    struct watchpoint *next;
} WP;

/* 全局 watchpoint 链表 */
extern WP *head;
extern WP *free_;

// 核心函数
void check_watchpoints();              // 检查 watchpoint 是否触发
WP* new_wp_for_expr(const char *e);    // 根据表达式创建 watchpoint
void free_wp(WP *wp);                  // 释放 watchpoint
void delete_wp(int no);                // 删除指定编号的 watchpoint
void info_wp();                        // 打印所有 watchpoint

#endif // CONFIG_WATCHPOINT

/* expr() 函数声明，用于解析表达式 */
word_t expr(char *e, bool *success);

#endif // __SDB_H__
