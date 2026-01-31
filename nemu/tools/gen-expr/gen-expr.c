#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <assert.h>

#define MAX_DEPTH 5
#define BUF_SIZE 65536

static char buf[BUF_SIZE] = {};
static char code_buf[BUF_SIZE + 128] = {};

static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

static void gen(char c) {
    size_t len = strlen(buf);
    if (len + 2 < BUF_SIZE) {
        buf[len] = c;
        buf[len+1] = '\0';
    }
}

static void gen_num_any() {
    unsigned num = rand();
    char tmp[16];
    sprintf(tmp, "%u", num);
    strcat(buf, tmp);
    strcat(buf, " ");
}

static void gen_num_nonzero() {
    unsigned num;
    do { num = rand(); } while (num == 0);
    char tmp[16];
    sprintf(tmp, "%u", num);
    strcat(buf, tmp);
    strcat(buf, " ");
}

static void gen_rand_expr_depth(int depth, int *used_div) {
    if (depth >= MAX_DEPTH) {
        gen_num_any();
        return;
    }

    int choice = rand() % 3;

    if (choice == 0) {
        gen_num_any();
    }
    else if (choice == 1) {
        gen('(');
        gen_rand_expr_depth(depth + 1, used_div);
        gen(')');
    }
    else {
        // 左子树
        gen_rand_expr_depth(depth + 1, used_div);

        char op;
        if (*used_div) {
            char ops[] = "+-*";
            op = ops[rand() % 3];
        } else {
            char ops[] = "+-*/";
            op = ops[rand() % 4];
        }

        gen(op);
        strcat(buf, " ");

        if (op == '/') {
            *used_div = 1;
            gen_num_nonzero();   // 右边永远只是一个非0数字
        } else {
            gen_rand_expr_depth(depth + 1, used_div);
        }
    }
}

void gen_rand_expr() {
    buf[0] = '\0';
    int used_div = 0;
    gen_rand_expr_depth(0, &used_div);
}

int main(int argc, char *argv[]) {
    srand(time(NULL));
    int loop = 1;
    if (argc > 1) sscanf(argv[1], "%d", &loop);

    for (int i = 0; i < loop; i++) {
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

        unsigned result;
        if (fscanf(fp, "%u", &result) != 1) {
    fprintf(stderr, "read result failed\n");
    return 1;
}

        pclose(fp);

        printf("%u %s\n", result, buf);
    }
    return 0;
}
