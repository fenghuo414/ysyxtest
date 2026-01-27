#ifndef CONFIG_WATCHPOINT
#define CONFIG_WATCHPOINT 1
#endif

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <memory/paddr.h>
#include "sdb.h"

#ifdef CONFIG_WATCHPOINT
// 声明监视点相关函数
void check_watchpoints();
WP* new_wp_for_expr(const char *e);
void delete_wp(int no);
void info_wp();
#endif

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();


/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}
static int cmd_si(char *args) {
  int n = 1;  

  if (args != NULL) {
    n = strtol(args, NULL, 10);  
  }

  cpu_exec(n);

  return 0;
}

static int cmd_info(char *args) {
    if (!args) { 
        printf("Usage: info r/w\n"); 
        return 0; 
    }
    if (strcmp(args, "r") == 0) { 
        isa_reg_display();  // 原来的寄存器输出
    } 
    else if (strcmp(args, "w") == 0) { 
        info_wp();          // 新增监视点输出
    }
    else { 
        printf("Unknown info command '%s'\n", args); 
    }
    return 0;
}


static int cmd_x(char *args) {
  if (args == NULL) {
    printf("Usage: x N ADDR\n");
    return 0;
  }
  
  char *n_str = strtok(args, " ");
  char *addr_str = strtok(NULL, " ");

  if (n_str == NULL || addr_str == NULL) {
    printf("Usage: x N ADDR\n");
    return 0;
  }

  int n = strtol(n_str, NULL, 10);
  paddr_t addr = strtol(addr_str, NULL, 16);

  for (int i = 0; i < n; i++) {
    word_t data = paddr_read(addr + i * 4, 4);
    printf("0x%08x: 0x%08x\n", addr + i * 4, data);
  }

  return 0;
}

static int cmd_p(char *args) {
    bool success = true;
    word_t result = expr(args, &success);  // expr 是求值的函数

    if (success) {
      printf("Result: %#x\n", (int32_t)result);   // 打印求值结果
    } else {
        printf("Invalid expression\n");
    }
    return 0;
}

int cmd_w(char *args) {
#ifdef CONFIG_WATCHPOINT
    WP* wp = new_wp_for_expr(args);
    bool success = true;
    wp->value = expr(args, &success);   // 初始化初始值
    if (!success) {
        printf("Invalid expression for watchpoint!\n");
        free_wp(wp);
        return -1;
    }
    printf("Watchpoint %d set on '%s', initial value = 0x%08x\n", wp->NO, args, wp->value);
#endif
    return 0;
}

static int cmd_d(char *args) {
    if (!args) { printf("Usage: d N\n"); return 0; }
    int no = atoi(args);
    delete_wp(no);
    return 0;
}


static int cmd_help(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Step the program for N instructions", cmd_si },
  { "info", "Display information about the program", cmd_info },
  { "x", "Scan memory", cmd_x },
  { "p", "Evaluate expression", cmd_p },
  { "w", "Set a watchpoint on expression", cmd_w },
  { "d", "Delete watchpoint by number", cmd_d },
 


  /* TODO: Add more commands */

};


#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}


