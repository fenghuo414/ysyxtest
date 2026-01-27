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

#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;                 // 编号
  struct watchpoint *next; // 链表指针

  char expr[256];          // 监视点表达式
  int32_t value;           // 上一次表达式的值
} WP;


static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}
WP* new_wp() {
    if (free_ == NULL) {
        printf("No free watchpoints!\n");
        assert(0);  // 没有空闲监视点，直接报错
    }

    // 取出 free_ 链表第一个节点
    WP *wp = free_;
    free_ = free_->next;

    // 初始化节点
    wp->next = head;
    head = wp;
    wp->value = 0;
    wp->expr[0] = '\0';

    return wp;
}

void free_wp(WP *wp) {
    if (wp == NULL) return;

    // 从 head 链表删除 wp
    if (head == wp) {
        head = head->next;
    } else {
        WP *p = head;
        while (p != NULL && p->next != wp) p = p->next;
        if (p != NULL) p->next = wp->next;
    }

    // 插入到 free_ 链表开头
    wp->next = free_;
    free_ = wp;
}
WP* new_wp_for_expr(const char *e) {
    WP *wp = new_wp();           // 从池中分配一个
    strncpy(wp->expr, e, sizeof(wp->expr) - 1);
    wp->expr[sizeof(wp->expr) - 1] = '\0';
    bool success = true;
    wp->value = expr(wp->expr, &success);  // 初始化值
    if (!success) {
        printf("Invalid expression for watchpoint!\n");
        free_wp(wp);
        return NULL;
    }
    printf("Watchpoint %d set on '%s'\n", wp->NO, wp->expr);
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
        printf("%d\t%s\t%d\n", wp->NO, wp->expr, wp->value);
        wp = wp->next;
    }
}

