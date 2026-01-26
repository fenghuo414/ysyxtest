#include <isa.h>
#include <regex.h>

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

// 函数前向声明
word_t eval(int p, int q, bool *success);
int find_main_operator(int p, int q);
int get_operator_priority(int op_type);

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

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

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

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        int type = rules[i].token_type;

        // 如果是空格，则跳过
        if (type == TK_NOTYPE) {
          continue;  // Skip the space and move to the next token
        }

        // 否则，将token信息存储
        tokens[nr_token].type = type;
        strncpy(tokens[nr_token].str, substr_start, substr_len);
        tokens[nr_token].str[substr_len] = '\0';
        nr_token++;
        break;
      }
    }

    // 如果没有匹配的规则，打印出错信息
    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  // 在最后跳过所有的空白字符
  while (e[position] == ' ' || e[position] == '\t' || e[position] == '\n') {
    position++;
  }

  // 如果字符串还有剩余内容，则认为输入无效
  if (e[position] != '\0') {
    printf("Invalid expression\n");
    return false;
  }

  return true;
}



word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  for (int i = 0; i < nr_token; i++) {
    printf("token[%d]: type=%d, str=%s\n", i, tokens[i].type, tokens[i].str);
  }

  // 调用递归求值函数
  word_t result = eval(0, nr_token - 1, success);

  return result;
}

word_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    // 单一数字的情况
    if (tokens[p].type == TK_NUM) {
      return strtol(tokens[p].str, NULL, 10);
    } else {
      *success = false;
      return 0;
    }
  }
  else if (tokens[p].type == '(' && tokens[q].type == ')') {
    // 括号包围的情况
    return eval(p + 1, q - 1, success);
  }
  else {
    // 找到主运算符
    int op = find_main_operator(p, q);
    if (op == -1) {
      *success = false;
      return 0;
    }

    word_t val1 = eval(p, op - 1, success);  // 左侧子表达式
    word_t val2 = eval(op + 1, q, success);  // 右侧子表达式

    if (!*success) return 0;  // 如果子表达式求值失败

    switch (tokens[op].type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': return val1 / val2;
      case TK_EQ: return (val1 == val2);  // 比较运算符
      default: *success = false; return 0;
    }
  }
}

int find_main_operator(int p, int q) {
  int level = 0;
  int op_pos = -1;
  int min_priority = 3;  // 最高优先级

  // 查找运算符，优先级从低到高
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') {
      level++;
    } else if (tokens[i].type == ')') {
      level--;
    } else if (level == 0) {  // 当前是外层运算符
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
    default: return 3;  // 非运算符
  }
}
