#include <common.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();


word_t expr(char *e, bool *success);


int main(int argc, char *argv[]) {
    // expr 测试模式
   if (argc == 3 && strcmp(argv[1], "--expr-test") == 0) {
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
          printf("RAW: [%s]\n", line);
    // 去掉换行
    line[strcspn(line, "\n")] = '\0';
   
    // 跳过空行
    if (strlen(line) == 0) continue;

    char *space = strchr(line, ' ');
    if (!space) {
        printf("SKIP (no space): [%s]\n", line);
        continue;
    }

    *space = '\0';
    char *expr_str = space + 1;
    printf("EVAL: [%s]\n", expr_str); 
    // expr 可能为空
    if (*expr_str == '\0') {
        printf("SKIP (empty expr): [%s]\n", line);
        continue;
    }

    unsigned long long expected = strtoull(line, NULL, 10);

    bool success = true;
    word_t result = expr(expr_str, &success);

    if (!success) {
        printf("INVALID: %s\n", expr_str);
        continue;
    }

    total++;
    if ((uint32_t)expected == (uint32_t)result) correct++;
    else printf("FAIL: expected=%u, got=%u, expr=%s\n",
                (uint32_t)expected, (uint32_t)result, expr_str);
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
    return is_exit_status_bad();
}

