#include <isa.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

enum {
  TK_NOTYPE = 256, TK_EQ, TK_NUM, TK_NEG
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},         // plus
  {"==", TK_EQ}, 
  {"[0-9]+", TK_NUM},
  {"-", '-'},
  {"\\*", '*'},
  {"/", '/'},
  {"\\(", '('},
  {"\\)", ')'},
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))

static regex_t re[NR_REGEX] = {};

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] = {};
static int nr_token = 0;

// 函数前向声明
word_t eval(int p, int q, bool *success);
int find_main_operator(int p, int q);
int get_operator_priority(int op_type);
bool check_parentheses(int p, int q);

void init_regex() {
  for (int i = 0; i < NR_REGEX; i++) {
    int ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      char error_msg[128];
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

static bool make_token(char *e) {
  int position = 0;
  nr_token = 0;

  while (e[position] != '\0') {
    int i;
    regmatch_t pmatch;
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        int substr_len = pmatch.rm_eo;
        char *substr_start = e + position;
        int type = rules[i].token_type;
        position += substr_len;

        if (type == TK_NOTYPE) continue; // skip spaces

        // 处理负号，一元负号
        if (type == '-') {
          bool unary = false;
          if (nr_token == 0 || tokens[nr_token - 1].type == '(' ||
              tokens[nr_token - 1].type == '+' || tokens[nr_token - 1].type == '-' ||
              tokens[nr_token - 1].type == '*' || tokens[nr_token - 1].type == '/') {
            unary = true;
          }

          if (unary) {
            if (e[position] >= '0' && e[position] <= '9') {
              // 负数 token
              char negative_number[32];
              int len = 0;
              negative_number[len++] = '-';
              while (e[position] >= '0' && e[position] <= '9') {
                negative_number[len++] = e[position++];
              }
              negative_number[len] = '\0';

              tokens[nr_token].type = TK_NUM;
              strncpy(tokens[nr_token].str, negative_number, len);
              nr_token++;
              break;
            }
            else if (e[position] == '(') {
              // 一元负号作用于括号
              tokens[nr_token].type = TK_NEG;
              tokens[nr_token].str[0] = '-';
              tokens[nr_token].str[1] = '\0';
              nr_token++;
              break;
            }
          }
        }

        // 普通 token
        tokens[nr_token].type = type;
        strncpy(tokens[nr_token].str, substr_start, substr_len);
        tokens[nr_token].str[substr_len] = '\0';
        nr_token++;
        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }
  return true;
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  for (int i = 0; i < nr_token; i++) {
    printf("Tokens: [%s] ", tokens[i].str);
  }
  printf("\n");

  return eval(0, nr_token - 1, success);
}

// 检查是否是括号包围的合法表达式
bool check_parentheses(int p, int q) {
  if (q - p + 1 < 2) return false;
  if (tokens[p].type != '(' || tokens[q].type != ')') return false;

  int balance = 0;
  for (int i = p + 1; i < q; i++) {
    if (tokens[i].type == '(') balance++;
    if (tokens[i].type == ')') balance--;
    if (balance < 0) return false;
  }
  return balance == 0;
}

word_t eval(int p, int q, bool *success) {
  if (p > q) { *success = false; return 0; }

  // 单个 token
  if (p == q) {
    if (tokens[p].type == TK_NUM) return atoi(tokens[p].str);
    *success = false;
    return 0;
  }

  // 括号包围
  if (check_parentheses(p, q)) return eval(p + 1, q - 1, success);

  // 一元负号
  if (tokens[p].type == TK_NEG) return -eval(p + 1, q, success);

  // 二元运算符
  int op = find_main_operator(p, q);
  word_t val1 = eval(p, op - 1, success);
  word_t val2 = eval(op + 1, q, success);

  switch (tokens[op].type) {
    case '+': return val1 + val2;
    case '-': return val1 - val2;
    case '*': return val1 * val2;
    case '/': return val1 / val2;
    default: *success = false; return 0;
  }
}

// 查找主运算符（优先级低的最外层）
int find_main_operator(int p, int q) {
  int level = 0, op_pos = -1, min_priority = 10;
  for (int i = p; i <= q; i++) {
    int t = tokens[i].type;
    if (t == '(') { level++; continue; }
    if (t == ')') { level--; continue; }
    if (level == 0) {
      int pri = get_operator_priority(t);
      if (pri <= min_priority) { min_priority = pri; op_pos = i; }
    }
  }
  return op_pos;
}

// 运算符优先级
int get_operator_priority(int op_type) {
  switch (op_type) {
    case TK_EQ: return 0;
    case '+': case '-': return 1;
    case '*': case '/': return 2;
    case TK_NEG: return 3; // 一元负号最高优先级
    default: return 10;    // 非运算符
  }
}
