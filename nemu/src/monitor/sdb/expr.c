#include <isa.h>
#include <regex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

#define NR_REGEX (sizeof(rules)/sizeof(rules[0]))

static regex_t re[NR_REGEX] = {};

// 函数前向声明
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

static Token tokens[32] = {};
static int nr_token = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        position += substr_len;

        int type = rules[i].token_type;

        if (type == TK_NOTYPE) continue;  // skip spaces

        // 判断负号是否为一元负号
        if (type == '-') {
          if (nr_token == 0 || tokens[nr_token - 1].type == '(' ||
              tokens[nr_token - 1].type == '+' || tokens[nr_token - 1].type == '-' ||
              tokens[nr_token - 1].type == '*' || tokens[nr_token - 1].type == '/' ||
              tokens[nr_token - 1].type == TK_EQ) {
            // 一元负号
            tokens[nr_token].type = TK_NEG;
            strcpy(tokens[nr_token].str, "-");
            nr_token++;
            break;
          }
        }

        // 处理数字
        if (type == TK_NUM) {
          strncpy(tokens[nr_token].str, substr_start, substr_len);
          tokens[nr_token].str[substr_len] = '\0';
          tokens[nr_token].type = type;
          nr_token++;
          break;
        }

        // 其他 token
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
  if (p == q) {
    if (tokens[p].type == TK_NUM) return atoi(tokens[p].str);
    *success = false;
    return 0;
  }
  if (check_parentheses(p, q)) return eval(p + 1, q - 1, success);

  // 一元负号
  if (tokens[p].type == TK_NEG) {
    word_t val = eval(p + 1, q, success);
    return -val;
  }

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

int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 3;

  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') level++;
    else if (tokens[i].type == ')') level--;
    else if (level == 0 && tokens[i].type != TK_NEG) {
      int priority = get_operator_priority(tokens[i].type);
      if (priority <= min_priority) {
        min_priority = priority;
        op_pos = i;
      }
    }
  }

  return op_pos;
}

int get_operator_priority(int op_type) {
  switch (op_type) {
    case '+': case '-': return 1;
    case '*': case '/': return 2;
    case TK_EQ: return 0;
    default: return 3;
  }
}
