#include <isa.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

enum {
  TK_NOTYPE = 256, TK_EQ, TK_NUM, TK_NEG
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},       // spaces
  {"\\+", '+'},            // plus
  {"==", TK_EQ}, 
  {"[0-9]+", TK_NUM},
  {"-", '-'},              // minus or negative
  {"\\*", '*'},
  {"/", '/'},
  {"\\(", '('},
  {"\\)", ')'},
};

#define NR_REGEX (sizeof(rules)/sizeof(rules[0]))
static regex_t re[NR_REGEX] = {};

// 函数前向声明
word_t eval(int p, int q, bool *success);
int find_main_operator(int p, int q);
int get_operator_priority(int op_type);
bool check_parentheses(int p, int q);

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] = {};
static int nr_token = 0;

// 编译正则
void init_regex() {
  char error_msg[128];
  for (int i = 0; i < NR_REGEX; i++) {
    int ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

// 生成 token
static bool make_token(char *e) {
  int position = 0;
  nr_token = 0;
  while (e[position] != '\0') {
    int i;
    regmatch_t pmatch;
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        int type = rules[i].token_type;
        int len = pmatch.rm_eo;
        char *substr_start = e + position;

        position += len;

        if (type == TK_NOTYPE) continue;

        // 处理一元负号
        if (type == '-') {
          if (nr_token == 0 || tokens[nr_token - 1].type == '(' ||
              tokens[nr_token - 1].type == '+' || tokens[nr_token - 1].type == '-' ||
              tokens[nr_token - 1].type == '*' || tokens[nr_token - 1].type == '/') {
            // 作为一元负号
            type = TK_NEG;
          }
        }

        strncpy(tokens[nr_token].str, substr_start, len);
        tokens[nr_token].str[len] = '\0';
        tokens[nr_token].type = type;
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

// 打印 token 用于调试
static void print_tokens() {
  printf("Tokens: ");
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == TK_NEG) printf("[-NEG] ");
    else printf("[%s] ", tokens[i].str);
  }
  printf("\n");
}

// 检查是否是括号包围的合法表达式
bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') return false;
  int balance = 0;
  for (int i = p + 1; i < q; i++) {
    if (tokens[i].type == '(') balance++;
    if (tokens[i].type == ')') balance--;
    if (balance < 0) return false;
  }
  return balance == 0;
}

// 获取运算符优先级
int get_operator_priority(int op_type) {
  switch(op_type) {
    case TK_EQ: return 0;
    case '+': case '-': return 1;
    case '*': case '/': return 2;
    case TK_NEG: return 3; // 一元负号优先最高
    default: return 4;
  }
}

// 找主运算符
int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 4;

  for (int i = p; i <= q; i++) {
    int t = tokens[i].type;
    if (t == '(') level++;
    else if (t == ')') level--;
    else if (level == 0 && t != TK_NUM) {
      int pri = get_operator_priority(t);
      if (pri <= min_priority) {
        min_priority = pri;
        op_pos = i;
      }
    }
  }
  return op_pos;
}

// 递归求值
word_t eval(int p, int q, bool *success) {
  if (p > q) { *success=false; return 0; }
  if (p == q) { *success=true; return atoi(tokens[p].str); }

  if (check_parentheses(p,q)) return eval(p+1, q-1, success);

  int op = find_main_operator(p,q);
  if (op == -1) { *success=false; return 0; }

  if (tokens[op].type == TK_NEG) {
    word_t val = eval(op+1, q, success);
    return -val;
  } else {
    word_t val1 = eval(p, op-1, success);
    word_t val2 = eval(op+1, q, success);
    switch(tokens[op].type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': return val1 / val2;
      case TK_EQ: return val1 == val2;
      default: *success=false; return 0;
    }
  }
}

// 入口函数
word_t expr(char *e, bool *success) {
  if (!make_token(e)) { *success=false; return 0; }
  print_tokens();
  return eval(0, nr_token-1, success);
}
