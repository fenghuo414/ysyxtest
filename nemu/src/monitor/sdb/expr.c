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

        // 如果是负号，且下一个字符是数字或左括号，则认为这是负数
                // 如果是负号，判断是否为负数（而非减法运算符）
        // 负数的条件：1) 在表达式开头 或 2) 前一个token是运算符或左括号
        if (type == '-' && (nr_token == 0 || tokens[nr_token - 1].type == '(' || tokens[nr_token - 1].type == '+' || tokens[nr_token - 1].type == '-' || tokens[nr_token - 1].type == '*' || tokens[nr_token - 1].type == '/')) {
          // 检查负号后面是否有数字
          if (e[position] >= '0' && e[position] <= '9') {
            // 创建负数token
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
            continue;
          }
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
// 检查是否是括号包围的合法表达式
bool check_parentheses(int p, int q) {
  // 如果表达式的长度小于2，则不能是括号表达式
  if (q - p + 1 < 2) {
    return false;
  }

  // 如果第一个字符是 '(' 且最后一个字符是 ')'
  if (tokens[p].type == '(' && tokens[q].type == ')') {
    // 检查括号内是否没有其他括号
    int balance = 0;
    for (int i = p + 1; i < q; i++) {
      if (tokens[i].type == '(') balance++;
      if (tokens[i].type == ')') balance--;
      if (balance < 0) return false;  // 括号不匹配
    }
    return balance == 0;  // 如果 balance 不是 0，说明括号没有匹配
  }

  return false;
}

word_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) {
    /* 单个token, 如果是数字，则返回其值 */
    if (tokens[p].type == TK_NUM) {
      return atoi(tokens[p].str);  // 直接转换为整数
    }
  }
  else if (check_parentheses(p, q) == true) {
    /* 如果是括号包围的表达式，直接计算括号内的表达式 */
    return eval(p + 1, q - 1, success);
  }
  else {
    /* 寻找主运算符并递归计算子表达式 */
    int op = find_main_operator(p, q);
    word_t val1 = eval(p, op - 1, success);
    word_t val2 = eval(op + 1, q, success);

    switch (tokens[op].type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': return val1 / val2;
      default:
        *success = false;
        return 0;
    }
  }

  // 如果没有匹配的情况，返回 0
  *success = false;
  return 0;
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
