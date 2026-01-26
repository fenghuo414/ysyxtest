#include <common.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

// 你实现的表达式求值函数
unsigned expr(const char *e);

// token 数组大小修改示例（放在 expr.c 或对应头文件中）

// Token tokens[MAX_TOKEN]; // 在 expr.c 中定义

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
            unsigned long long expected;
            char expr_str[65536];

            // 拆分生成器输出：结果 + 表达式
            if (sscanf(line, "%llu %[^\n]", &expected, expr_str) != 2)
                continue;

            unsigned result32 = expr(expr_str);  // expr 返回 32 位
            total++;
            if ((unsigned)expected == result32) correct++;
            else printf("FAIL: expected=%u, got=%u, expr=%s\n",
                        (unsigned)expected, result32, expr_str);
        }

        fclose(fp);

        printf("Total: %d, Correct: %d, Accuracy: %.2f%%\n",
               total, correct, total ? (100.0 * correct / total) : 0.0);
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

