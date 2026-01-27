#include <common.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();
void init_regex(void);


word_t expr(char *e, bool *success);


int main(int argc, char *argv[]) {
    // expr 测试模式
   if (argc == 3 && strcmp(argv[1], "--expr-test") == 0) {
     init_regex();
    const char *input_file = argv[2];
    FILE *fp = fopen(input_file, "r");
    if (!fp) {
        perror("fopen");
        return 1;
    }
    printf("Opened input file: %s\n", input_file);

    char line[65536];
    int total = 0;
    int correct = 0;

  while (fgets(line, sizeof(line), fp)) {
    unsigned long long expected;
    char expr_str[65536];

    if (sscanf(line, "%llu %[^\n]", &expected, expr_str) != 2)
        continue;

    bool success = true;
    unsigned result32 = expr(expr_str, &success);

    if (!success) {
        printf("INVALID: %s\n", expr_str);
        continue;
    }

    total++;
    if ((unsigned)expected == result32) correct++;
    else printf("FAIL: expected=%u, got=%u, expr=%s\n",
                (unsigned)expected, result32, expr_str);
}


    fclose(fp);
    printf("Total: %d, Correct: %d\n", total, correct);
    return 0;
}

    // NEMU 原流程
#ifdef CONFIG_TARGET_AM
    am_init_monitor();
#else
    init_monitor(argc, argv);
  
#endif

    engine_start();
    if (nemu_state.state == NEMU_ABORT) {
        return 1;  // CPU 异常
    } else {
        return 0;  // 正常退出，包括 NEMU_QUIT
    }
   
}

