#include "sdb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cpu/cpu.h>  // nemu_state

#ifdef CONFIG_WATCHPOINT

#define NR_WP 32

static WP wp_pool[NR_WP] = {};
WP *head = NULL;   // 已使用链表
WP *free_ = NULL;  // 空闲链表

// 初始化 watchpoint 池
void init_wp_pool() {
    for (int i = 0; i < NR_WP; i++) {
        wp_pool[i].NO = i;
        wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
    }
    head = NULL;
    free_ = wp_pool;
}

// 分配新的 watchpoint
WP* new_wp() {
    if (free_ == NULL) {
        printf("No free watchpoints!\n");
        return NULL;
    }
    WP *wp = free_;
    free_ = free_->next;

    wp->next = head;
    head = wp;
    wp->value = 0;
    wp->expr[0] = '\0';

    return wp;
}

// 释放 watchpoint
void free_wp(WP *wp) {
    if (!wp) return;

    if (head == wp) {
        head = head->next;
    } else {
        WP *p = head;
        while (p && p->next != wp) p = p->next;
        if (p) p->next = wp->next;
    }

    wp->next = free_;
    free_ = wp;
}

// 根据表达式创建 watchpoint
WP* new_wp_for_expr(const char *e) {
    WP *wp = new_wp();
    if (!wp) return NULL;

    strncpy(wp->expr, e, sizeof(wp->expr)-1);
    wp->expr[sizeof(wp->expr)-1] = '\0';

    bool success = true;
    wp->value = expr(wp->expr, &success);
    if (!success) {
        printf("Invalid expression for watchpoint!\n");
        free_wp(wp);
        return NULL;
    }

    printf("Watchpoint %d set on '%s', initial value = %d\n", wp->NO, wp->expr, wp->value);
    return wp;
}

// 删除编号为 no 的 watchpoint
void delete_wp(int no) {
    WP *wp = head;
    while (wp) {
        if (wp->NO == no) {
            free_wp(wp);
            printf("Watchpoint %d deleted\n", no);
            return;
        }
        wp = wp->next;
    }
    printf("No watchpoint %d found\n", no);
}

// 打印所有 watchpoint 信息
void info_wp() {
    WP *wp = head;
    printf("Num\tExpression\tValue\n");
    while (wp) {
        printf("%d\t%s\t%d\n", wp->NO, wp->expr, wp->value);
        wp = wp->next;
    }
}

// 检查 watchpoint
void check_watchpoints() {
    WP *wp = head;
    while (wp) {
        bool success = true;
        int32_t new_val = expr(wp->expr, &success);
        if (!success) {
            printf("Watchpoint %d expression invalid!\n", wp->NO);
            wp = wp->next;
            continue;
        }
        if (new_val != wp->value) {
            printf("Watchpoint %d triggered: %s\n", wp->NO, wp->expr);

            // 如果监视的表达式是PC或者寄存器，你想显示16进制
            if (strcmp(wp->expr, "$pc") == 0) {
                printf("Old value = %#x, New value = %#x\n", wp->value, new_val);
            } else {
                printf("Old value = 0x%08x, New value = 0x%08x\n", wp->value, new_val);
            }

            wp->value = new_val;
            nemu_state.state = NEMU_STOP;  // CPU 暂停
        }
        wp = wp->next;
    }
}

#endif // CONFIG_WATCHPOINT
