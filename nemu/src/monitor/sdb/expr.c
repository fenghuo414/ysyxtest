#include <isa.h>
#include <regex.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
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

#define NR_REGEX ARRLEN(rules)
static regex_t re[NR_REGEX] = {};

// 前向声明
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

static bool make_token(char *e) {
  int position = 0;
  nr_token = 0;
  
  while (e[position] != '\0') {
    int i;
    regmatch_t pmatch;
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;
        position += substr_len;
        int type = rules[i].token_type;

        if (type == TK_NOTYPE) continue;

        // 判断负数：1) 开头 2) 前一个 token 是运算符或 '('
        if (type == '-' && (nr_token == 0 || tokens[nr_token-1].type == '(' ||
                            tokens[nr_token-1].type == '+' || tokens[nr_token-1].type == '-' ||
                            tokens[nr_token-1].type == '*' || tokens[nr_token-1].type == '/')) {
          if (e[position] >= '0' && e[position] <= '9') {
            char negative[32];
            int len = 0;
            negative[len++] = '-';
            while (e[position] >= '0' && e[position] <= '9') {
              negative[len++] = e[position++];
            }
            negative[len] = '\0';
            tokens[nr_token].type = TK_NUM;
            strncpy(tokens[nr_token].str, negative, len);
            nr_token++;
            break;
          }
        }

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
  
  for (int i = 0; i < nr_token; i++)
    printf("Tokens: [%s] ", tokens[i].str);
  printf("\n");

  return eval(0, nr_token-1, success);
}

bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') return false;
  int level = 0;
  for (int i = p+1; i < q; i++) {
    if (tokens[i].type == '(') level++;
    if (tokens[i].type == ')') level--;
    if (level < 0) return false;
  }
  return level == 0;
}

word_t eval(int p, int q, bool *success) {
  if (p > q) { *success = false; return 0; }
  else if (p == q) {
    if (tokens[p].type == TK_NUM)
      return (word_t)atoi(tokens[p].str);  // 这里用 atoi
  }
  else if (check_parentheses(p, q)) {
    return eval(p+1, q-1, success);
  }
  else {
    int op = find_main_operator(p, q);
    int32_t val1 = (int32_t)eval(p, op-1, success);
    int32_t val2 = (int32_t)eval(op+1, q, success);

    switch (tokens[op].type) {
      case '+': return (word_t)(val1 + val2);
      case '-': return (word_t)(val1 - val2);
      case '*': return (word_t)(val1 * val2);
      case '/': return (word_t)(val1 / val2);
      default: *success = false; return 0;
    }
  }

  *success = false;
  return 0;
}

int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 3;

  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') level++;
    else if (tokens[i].type == ')') level--;
    else if (level == 0) {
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
