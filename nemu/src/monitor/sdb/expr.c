#include <isa.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

enum {
  TK_NOTYPE = 256, TK_EQ,
  TK_NUM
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

// 前向声明
word_t eval(int p, int q, bool *success);
int find_main_operator(int p, int q);
int get_operator_priority(int op_type);
bool check_parentheses(int p, int q);

void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[64] = {};
static int nr_token = 0;

// 生成 token
static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        int type = rules[i].token_type;
        int len = pmatch.rm_eo;
        char *substr_start = e + position;

        // 跳过空格
        if (type == TK_NOTYPE) {
          position += len;
          break;
        }

        // 判断负数：1) 在开头 或 2) 前一个 token 是运算符或左括号
        if (type == '-' && (nr_token == 0 || tokens[nr_token - 1].type == '('
                            || tokens[nr_token - 1].type == '+' 
                            || tokens[nr_token - 1].type == '-' 
                            || tokens[nr_token - 1].type == '*' 
                            || tokens[nr_token - 1].type == '/')) {
          // 后面是数字
          if (e[position + 1] >= '0' && e[position + 1] <= '9') {
            char buf[32];
            int k = 0;
            buf[k++] = '-';
            position++;  // 跳过负号
            while (e[position] >= '0' && e[position] <= '9') {
              buf[k++] = e[position++];
            }
            buf[k] = '\0';
            tokens[nr_token].type = TK_NUM;
            strncpy(tokens[nr_token].str, buf, 32);
            nr_token++;
            break;
          }
        }

        // 普通 token
        tokens[nr_token].type = type;
        strncpy(tokens[nr_token].str, substr_start, len);
        tokens[nr_token].str[len] = '\0';
        nr_token++;
        position += len;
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

// 检查是否被括号包围
bool check_parentheses(int p, int q) {
  if (q - p + 1 < 2) return false;
  if (tokens[p].type == '(' && tokens[q].type == ')') {
    int balance = 0;
    for (int i = p + 1; i < q; i++) {
      if (tokens[i].type == '(') balance++;
      if (tokens[i].type == ')') balance--;
      if (balance < 0) return false;
    }
    return balance == 0;
  }
  return false;
}

// 获取运算符优先级
int get_operator_priority(int op_type) {
  switch(op_type) {
    case TK_EQ: return 0;
    case '+': case '-': return 1;
    case '*': case '/': return 2;
    default: return 3;
  }
}

// 找主运算符
int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 3;

  for (int i = p; i <= q; i++) {
    int type = tokens[i].type;
    if (type == '(') level++;
    else if (type == ')') level--;
    else if (level == 0) {
      int prio = get_operator_priority(type);
      if (prio <= min_priority) {
        min_priority = prio;
        op_pos = i;
      }
    }
  }
  return op_pos;
}

// 递归计算表达式
word_t eval(int p, int q, bool *success) {
  if (p > q) { *success = false; return 0; }

  if (p == q) {
    if (tokens[p].type == TK_NUM) return atoi(tokens[p].str);
    *success = false; return 0;
  }

  if (check_parentheses(p, q)) return eval(p + 1, q - 1, success);

  int op = find_main_operator(p, q);
  word_t val1 = eval(p, op - 1, success);
  word_t val2 = eval(op + 1, q, success);

  switch (tokens[op].type) {
    case '+': return val1 + val2;
    case '-': return val1 - val2;
    case '*': return val1 * val2;
    case '/': return val1 / val2;
    case TK_EQ: return val1 == val2;
    default: *success = false; return 0;
  }
}

// expr 接口
word_t expr(char *e, bool *success) {
  if (!make_token(e)) { *success = false; return 0; }

  printf("Tokens: ");
  for (int i = 0; i < nr_token; i++) {
    printf("[%s] ", tokens[i].str);
  }
  printf("\n");

  return eval(0, nr_token - 1, success);
}
