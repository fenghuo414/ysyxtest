#include <isa.h>
#include <regex.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

enum {
  TK_NOTYPE = 256, TK_EQ, TK_NUM, TK_NEG
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},   // spaces
  {"\\+", '+'},        // plus
  {"==", TK_EQ},
  {"[0-9]+", TK_NUM},
  {"-", '-'},
  {"\\*", '*'},
  {"/", '/'},
  {"\\(", '('},
  {"\\)", ')'},
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))

static regex_t re[NR_REGEX];

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[8192];
static int nr_token;

uint64_t eval(int p, int q, bool *success);
int find_main_operator(int p, int q);
int get_operator_priority(int type);

void init_regex() {
  int i;
  char error_msg[128];
  for (i = 0; i < NR_REGEX; i++) {
    if (regcomp(&re[i], rules[i].regex, REG_EXTENDED) != 0) {
      regerror(1, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

static bool make_token(char *e) {
  int position = 0;
  nr_token = 0;

  while (e[position] != '\0') {
    bool matched = false;
    for (int i = 0; i < NR_REGEX; i++) {
      regmatch_t pmatch;
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        int len = pmatch.rm_eo;
        int type = rules[i].token_type;

        if (type == TK_NOTYPE) {
          position += len;
          matched = true;
          break;
        }

        // 处理一元负号
        if (type == '-' && (nr_token == 0 || tokens[nr_token-1].type=='(' ||
            tokens[nr_token-1].type=='+' || tokens[nr_token-1].type=='-' ||
            tokens[nr_token-1].type=='*' || tokens[nr_token-1].type=='/')) {
          type = TK_NEG;
        }

        tokens[nr_token].type = type;
        strncpy(tokens[nr_token].str, e + position, len);
        tokens[nr_token].str[len] = '\0';

        nr_token++;
        position += len;
        matched = true;
        break;
      }
    }

    if (!matched) {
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
   // printf("Tokens: [%s] ", tokens[i].str);
  }
  //printf("\n");

  uint64_t result = eval(0, nr_token-1, success);
  return (word_t)result;
}

bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')')
    return false;

  int level = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') level++;
    else if (tokens[i].type == ')') level--;
    if (level == 0 && i < q) return false;
  }
  return level == 0;
}



uint64_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    if (tokens[p].type == TK_NUM) {
      return (strtoul(tokens[p].str, NULL, 10));
    }
    *success = false;
    return 0;
  }
  else if (check_parentheses(p, q)) {
    return eval(p+1, q-1, success);
  }
  else {
    int op = find_main_operator(p, q);
    if (op < 0) {
      *success = false;
      return 0;
    }

    if (tokens[op].type == TK_NEG) {
      uint64_t val = eval(op+1, q, success);
      return (0 - val);
    }

    uint64_t val1 = eval(p, op-1, success);
    uint64_t val2 = eval(op+1, q, success);

    switch (tokens[op].type) {
      case '+': return (val1 + val2);
      case '-': return (val1 - val2);
      case '*': return (val1 * val2);
      case '/':
        if (val2 == 0) {
          *success = false;
          return 0;
        }
        return (val1 / val2);
      default:
        *success = false;
        return 0;
    }
  }
}

int get_operator_priority(int type) {
  switch (type) {
    case TK_EQ: return 0;
    case '+': case '-': return 1;
    case '*': case '/': return 2;
    case TK_NEG: return 3; // 一元负号优先级最高
    default: return 4;
  }
}

int is_right_assoc(int type) {
  return type == TK_NEG;   // 只有一元负号是右结合
}

int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 10;

  for (int i = q; i >= p; i--) {
    int t = tokens[i].type;

    if (t == ')') level++;
    else if (t == '(') level--;
    else if (level == 0 &&
            (t=='+'||t=='-'||t=='*'||t=='/'||t==TK_NEG||t==TK_EQ)) {

      int prio = get_operator_priority(t);

      if (prio < min_priority ||
         (prio == min_priority && is_right_assoc(t))) {
        min_priority = prio;
        op_pos = i;
      }
    }
  }
  return op_pos;
}



