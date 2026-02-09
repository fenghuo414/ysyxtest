#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Minimal watchpoint implementation adapted from NEMU's monitor.
 * Supports expressions: literal (dec/hex), $pc, xN (register), *ADDR (memory read),
 * and simple comparisons using == and !=.
 */

extern unsigned int npc_get_pc(void);
extern uint32_t npc_get_reg(int idx);
extern uint32_t pmem_read(uint32_t raddr, uint32_t pc);
/* sdb hooks */
extern void sdb_set_enabled(int v);
extern void sdb_poll(void);

#define NR_WP 32

typedef struct watchpoint {
    int NO;
    char expr[128];
    uint32_t value;
    struct watchpoint *next;
} WP;

static WP wp_pool[NR_WP];
static WP *head = NULL;
static WP *free_ = NULL;

static void trim_ws(const char *s, char *out, size_t out_sz) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = 0;
    while (s[n] && n + 1 < out_sz) {
        out[n] = s[n];
        n++;
    }
    out[n] = '\0';
    while (n > 0 && (out[n-1] == ' ' || out[n-1] == '\t')) {
        out[n-1] = '\0';
        n--;
    }
}

static int parse_uint32(const char *s, uint32_t *out) {
    if (!s || *s == '\0') return 0;
    int base = 0;
    for (const char *p = s; *p; p++) {
        if ((*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F')) {
            base = 16;
            break;
        }
    }
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) base = 16;
    char *end = NULL;
    unsigned long v = strtoul(s, &end, base ? base : 0);
    if (!end || end == s || *end != '\0') return 0;
    if (v > 0xffffffffUL) return 0;
    *out = (uint32_t)v;
    return 1;
}

static uint32_t eval_primary(const char *s, int *success) {
    char buf[128];
    trim_ws(s, buf, sizeof(buf));
    /* support optional leading '$' for registers, e.g. $x1 */
    const char *p = buf;
    if (buf[0] == '$') p = buf + 1;
    if (p[0] == 'p' && (p[1] == 'c' && p[2] == '\0')) {
        *success = 1;
        return npc_get_pc();
    }
    if (p[0] == 'x' || p[0] == 'X') {
        char *end = NULL;
        long idx = strtol(p + 1, &end, 10);
        if (end && *end == '\0' && idx >= 0 && idx < 32) {
            *success = 1;
            return npc_get_reg((int)idx);
        }
    }
    if (buf[0] == '*') {
        uint32_t addr = 0;
        if (parse_uint32(buf + 1, &addr)) {
            *success = 1;
            return pmem_read(addr, npc_get_pc());
        }
    }
    uint32_t val = 0;
    if (parse_uint32(buf, &val)) {
        *success = 1;
        return val;
    }
    *success = 0;
    return 0;
}

static uint32_t eval_expr_simple(const char *e, int *success) {
    /* support == and != */
    const char *pos = strstr(e, "==");
    if (pos) {
        char left[128]; char right[128];
        size_t l = pos - e;
        if (l >= sizeof(left)) l = sizeof(left)-1;
        strncpy(left, e, l); left[l] = '\0';
        strncpy(right, pos+2, sizeof(right)-1); right[sizeof(right)-1] = '\0';
        int s1=0,s2=0;
        uint32_t v1 = eval_primary(left, &s1);
        uint32_t v2 = eval_primary(right, &s2);
        *success = s1 && s2;
        return (v1 == v2) ? 1 : 0;
    }
    pos = strstr(e, "!=");
    if (pos) {
        char left[128]; char right[128];
        size_t l = pos - e;
        if (l >= sizeof(left)) l = sizeof(left)-1;
        strncpy(left, e, l); left[l] = '\0';
        strncpy(right, pos+2, sizeof(right)-1); right[sizeof(right)-1] = '\0';
        int s1=0,s2=0;
        uint32_t v1 = eval_primary(left, &s1);
        uint32_t v2 = eval_primary(right, &s2);
        *success = s1 && s2;
        return (v1 != v2) ? 1 : 0;
    }
    return eval_primary(e, success);
}

void init_wp_pool() {
    for (int i = 0; i < NR_WP; i++) {
        wp_pool[i].NO = i;
        wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
        wp_pool[i].expr[0] = '\0';
        wp_pool[i].value = 0;
    }
    head = NULL;
    free_ = wp_pool;
}

static WP* new_wp() {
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

WP* new_wp_for_expr(const char *e) {
    if (strcmp(e, "") == 0) return NULL;
    if (strcmp(e, "$pc") == 0) {
        /* discourage meaningless watchpoint */
        printf("Warning: watchpoint on $pc is allowed but consider using '$pc == X' instead.\n");
    }
    WP *wp = new_wp();
    if (!wp) return NULL;
    strncpy(wp->expr, e, sizeof(wp->expr)-1);
    wp->expr[sizeof(wp->expr)-1] = '\0';
    int success = 0;
    uint32_t val = eval_expr_simple(wp->expr, &success);
    if (!success) {
        printf("Invalid expression for watchpoint!\n");
        /* remove wp */
        head = wp->next;
        wp->next = free_;
        free_ = wp;
        return NULL;
    }
    wp->value = val;
    printf("Watchpoint %d set on '%s', initial value = 0x%08x\n", wp->NO, wp->expr, wp->value);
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

/* 返回 true 表示触发 */
void check_watchpoints() {
    WP *wp = head;
    int triggered = 0;
    while (wp) {
        int success = 0;
        uint32_t new_val = eval_expr_simple(wp->expr, &success);
        if (!success) {
            printf("Watchpoint %d expression invalid: %s\n", wp->NO, wp->expr);
            wp = wp->next;
            continue;
        }
        if (new_val != wp->value) {
            printf("Watchpoint %d triggered: %s\n", wp->NO, wp->expr);
            printf("Old value = 0x%x, New value = 0x%x\n", wp->value, new_val);
            wp->value = new_val;
            triggered = 1;
        }
        wp = wp->next;
    }
    if (triggered) {
        /* enable sdb; main loop will enter monitor on next cycle */
        sdb_set_enabled(1);
    }
}

#ifdef __cplusplus
}
#endif
