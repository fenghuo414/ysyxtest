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

static void gen_num() {
    if (strlen(buf) + 12 >= BUF_SIZE) return;
    unsigned num = rand();
    char tmp[12];
    sprintf(tmp, "%u", num);
    strcat(buf, tmp);
    strcat(buf, " ");
}

static int is_zero_expr(const char *s) {
    while (*s == ' ') s++;
    return (s[0] == '0' && (s[1] == '\0' || s[1] == ' ' || s[1] == '\n'));
}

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

void gen_rand_expr() {
    buf[0] = '\0';
    gen_rand_expr_depth(0);
}


int check_warnings() {
   // int ret = system("gcc /tmp/.code.c -o /tmp/.expr -Wall -Werror");
    int ret = system("gcc /tmp/.code.c -o /tmp/.expr -Wall -Werror >/dev/null 2>&1");
    return ret; 
}


int main(int argc, char *argv[]) {
    srand(time(NULL));
    int loop = 1;
    if (argc > 1) sscanf(argv[1], "%d", &loop);

    for (int i = 0; i < loop; i++) {
        int ret;
        do {
            gen_rand_expr();

            sprintf(code_buf, code_format, buf);

        
            FILE *fp = fopen("/tmp/.code.c", "w");
            assert(fp != NULL);
            fputs(code_buf, fp);
            fclose(fp);

      
            ret = check_warnings();

        } while (ret != 0);

        
        FILE *fp = popen("/tmp/.expr", "r");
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
