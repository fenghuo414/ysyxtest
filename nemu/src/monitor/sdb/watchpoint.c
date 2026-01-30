#include <isa.h>
#include <cpu/cpu.h>
#include "sdb.h"
#include <stdio.h>
#include <common.h>
#include <stdlib.h>
#include <string.h>



#define NR_WP 32

static WP wp_pool[NR_WP] = {};
WP *head = NULL;
WP *free_ = NULL;

void init_wp_pool() {
    for (int i = 0; i < NR_WP; i++) {
        wp_pool[i].NO = i;
        wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
    }
    head = NULL;
    free_ = wp_pool;
}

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

WP* new_wp_for_expr(const char *e) {
      if (strcmp(e, "$pc") == 0) {
        printf("Error: watchpoint on $pc is meaningless. Use '$pc == X' instead.\n");
        return NULL;
    }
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

    return wp;
}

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

void info_wp() {
    WP *wp = head;
    printf("Num\tExpression\tValue\n");
    while (wp) {
        printf("%d\t%s\t0x%08x\n", wp->NO, wp->expr, wp->value);
        wp = wp->next;
    }
}

/* 返回 true 表示应该停机 */
void check_watchpoints() {
#ifdef CONFIG_WATCHPOINT
    WP *wp = head;
    bool triggered = false;  // 标记是否有 watchpoint 触发

    while (wp) {
        bool success = true;
        word_t new_val = expr(wp->expr, &success);

        if (!success) {
            printf("Watchpoint %d expression invalid: %s\n",
                   wp->NO, wp->expr);
            wp = wp->next;
            continue;
        }

        if (new_val != wp->value) {
            printf("Watchpoint %d triggered: %s\n",
                   wp->NO, wp->expr);
            printf("Old value = 0x%x, New value = 0x%x\n",
                   wp->value, new_val);

            wp->value = new_val;  // 更新值
            triggered = true;      // 标记触发
        }

        wp = wp->next;
    }

    // 遍历完所有 watchpoint 后再停机
    if (triggered) {
        nemu_state.state = NEMU_STOP;
    }
#endif
}

