#include <isa.h>
#include <regex.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <memory/vaddr.h>


enum {
  TK_NOTYPE = 256,
  TK_EQ,        // ==
  TK_NEQ,       // !=
  TK_AND,       // &&
  TK_NUM,       // 十进制
  TK_HEX,       // 十六进制
  TK_REG,       // 寄存器 $eax
  TK_NEG,       // 负号
  TK_DEREF,    // 指针解引用 *
  TK_GT,
  TK_LT,
  TK_GE,
  TK_LE
};


static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},
{"\\$[a-zA-Z][a-zA-Z0-9]*", TK_REG},
{"0[xX][0-9a-fA-F]+", TK_HEX},
{"[0-9]+", TK_NUM},
{"==", TK_EQ},
{"!=", TK_NEQ},
{"&&", TK_AND},
{">=", TK_GE},
{"<=", TK_LE},
{">",  TK_GT},
{"<",  TK_LT},
{"\\+", '+'},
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

int32_t eval(int p, int q, bool *success);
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
        int len = pmatch.rm_eo - pmatch.rm_so;  // ✅ 必须是 rm_eo - rm_so
        int type = rules[i].token_type;

        if (type == TK_NOTYPE) { // 空格直接跳过
          position += len;
          matched = true;
          break;
        }

        // 填充 token
        tokens[nr_token].type = type;
        strncpy(tokens[nr_token].str, e + position + pmatch.rm_so, len);
        tokens[nr_token].str[len] = '\0';

        // 调试打印
        printf("type=%d str=%s\n", tokens[nr_token].type, tokens[nr_token].str);

        nr_token++;
        position += len;  // ✅ 先拷贝，再移动 position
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
   *success = true; 
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  for (int i = 0; i < nr_token; i++) {
  if (tokens[i].type == '-' &&
      (i == 0 || 
       tokens[i-1].type == '+' ||
       tokens[i-1].type == '-' ||
       tokens[i-1].type == '*' ||
       tokens[i-1].type == '/' ||
       tokens[i-1].type == '(' ||
       tokens[i-1].type == TK_EQ ||
       tokens[i-1].type == TK_NEQ ||
       tokens[i-1].type == TK_AND)) {
    tokens[i].type = TK_NEG;
  }

  if (tokens[i].type == '*' &&
      (i == 0 || 
       tokens[i-1].type == '+' ||
       tokens[i-1].type == '-' ||
       tokens[i-1].type == '*' ||
       tokens[i-1].type == '/' ||
       tokens[i-1].type == '(' ||
       tokens[i-1].type == TK_EQ ||
       tokens[i-1].type == TK_NEQ ||
       tokens[i-1].type == TK_AND)) {
    tokens[i].type = TK_DEREF;
  }
}

  for (int i = 0; i < nr_token; i++) {
    printf("Tokens: [%s] ", tokens[i].str);
  }
  printf("\n");

  int32_t r = eval(0, nr_token-1, success);
  return (word_t)r; 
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



int32_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    if (tokens[p].type == TK_NUM) {
      return strtoul(tokens[p].str, NULL, 10);
    }
    else if (tokens[p].type == TK_HEX) {
      return strtoul(tokens[p].str, NULL, 16);
    }
    else if (tokens[p].type == TK_REG) {
      bool ok = true;
      word_t val = isa_reg_str2val(tokens[p].str + 1, &ok);
      if (!ok) *success = false;
      return val;
    }
    else {
      *success = false;
      return 0;
    }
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
      int32_t val = eval(op+1, q, success);
      return -val;
    }

    if (tokens[op].type == TK_DEREF) {
      word_t addr = eval(op+1, q, success);
      return vaddr_read(addr, 4);
    }

    int32_t val1 = eval(p, op-1, success);
    int32_t val2 = eval(op+1, q, success);

 switch(tokens[op].type) {
    case '+': return val1 + val2;
    case '-': return val1 - val2;
    case '*': return val1 * val2;
    case '/': return val2==0 ? (*success=false,0) : val1/val2;

    case TK_EQ: return val1 == val2;
    case TK_NEQ: return val1 != val2;
    case TK_AND: return val1 && val2;

    case TK_LT:  return val1 < val2;
    case TK_LE:  return val1 <= val2;
    case TK_GT:  return val1 > val2;
    case TK_GE:  return val1 >= val2;

    default: *success = false; return 0;
}

  }
}



int get_operator_priority(int type) {
    switch(type) {
        case TK_AND: return 0;    // 最低优先级
        case TK_EQ: case TK_NEQ: return 1;
        case TK_LT: case TK_LE: case TK_GT: case TK_GE: return 2;
        case '+': case '-': return 3;
        case '*': case '/': return 4;
        case TK_NEG: case TK_DEREF: return 5; // 一元运算最高
        default: return 6;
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
        (t=='+'||t=='-'||t=='*'||t=='/'||
         t==TK_NEG||t==TK_DEREF||
         t==TK_EQ||t==TK_NEQ||t==TK_AND||
         t==TK_LT||t==TK_LE||t==TK_GT||t==TK_GE)) {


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




