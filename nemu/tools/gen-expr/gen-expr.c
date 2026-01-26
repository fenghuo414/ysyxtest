/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
***************************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

#define MAX_DEPTH 5
#define BUF_SIZE 65536

// ===================== 生成器缓冲区 =====================
static char buf[BUF_SIZE] = {};
static char code_buf[BUF_SIZE + 128] = {}; // a little larger than `buf`

static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

// ===================== 辅助函数 =====================
static void gen(char c) {
    if (strlen(buf) + 2 < BUF_SIZE) {
        size_t len = strlen(buf);
        buf[len] = c;
        buf[len+1] = '\0';
    }
}

static void gen_num() {
    if (strlen(buf) + 12 >= BUF_SIZE) return;
    unsigned int num = rand();
    char tmp[12];
    sprintf(tmp, "%u", num);
    strcat(buf, tmp);
    if (rand() % 2) strcat(buf, " ");
}

static void gen_rand_op() {
    char ops[] = "+-*/";
    char op = ops[rand() % 4];
    gen(op);
    if (rand() % 2) strcat(buf, " ");
}

static int is_zero_expr(const char *s) {
    while (*s == ' ') s++;
    return (s[0] == '0' && (s[1] == '\0' || s[1] == ' ' || s[1] == '\n'));
}

// ===================== 随机表达式生成 =====================
static void gen_rand_expr_depth(int depth) {
    if (depth > MAX_DEPTH) {
        gen_num();
        return;
    }

    int choice = rand() % 3;
    if (choice == 0) {
        gen_num();
    } else if (choice == 1) {
        gen('(');
        gen_rand_expr_depth(depth + 1);
        gen(')');
    } else {
        gen_rand_expr_depth(depth + 1);

        char ops[] = "+-*/";
        char op = ops[rand() % 4];
        gen(op);
        if (rand() % 2) strcat(buf, " ");

        if (op == '/') {
            char right[BUF_SIZE] = {};
            do {
                size_t old_len = strlen(buf);
                buf[old_len] = '\0';
                gen_rand_expr_depth(depth + 1);
                strcpy(right, buf + old_len);
                buf[old_len] = '\0';
            } while (is_zero_expr(right));
            strcat(buf, right);
        } else {
            gen_rand_expr_depth(depth + 1);
        }
    }
}

// 原来的接口
void gen_rand_expr() {
    buf[0] = '\0';
    gen_rand_expr_depth(0);
}

// ===================== 主函数 =====================
int main(int argc, char *argv[]) {
    int seed = time(0);
    srand(seed);
    int loop = 1;
    if (argc > 1) {
        sscanf(argv[1], "%d", &loop);
    }

    int i;
    for (i = 0; i < loop; i ++) {
        gen_rand_expr();

        sprintf(code_buf, code_format, buf);

        FILE *fp = fopen("/tmp/.code.c", "w");
        assert(fp != NULL);
        fputs(code_buf, fp);
        fclose(fp);

        int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
        if (ret != 0) continue;

        fp = popen("/tmp/.expr", "r");
        assert(fp != NULL);

        int result;
        ret = fscanf(fp, "%d", &result);
        pclose(fp);

        printf("%u %s\n", result, buf);
    }

    return 0;
}
