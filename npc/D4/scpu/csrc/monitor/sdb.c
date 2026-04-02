#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "trace.h"
#include "iringbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

static int sdb_enabled = 1;
static int sdb_print_pc_after_step = 0;
static uint32_t sdb_last_instr = 0;
static int sdb_last_instr_valid = 0;
static uint32_t sdb_last_pc = 0;

static int sdb_si_remaining = 0;
static int sdb_trace_on_continue = 0;

extern void init_wp_pool(void);
extern void check_watchpoints(void);
extern void info_wp(void);
extern void delete_wp(int no);
extern void *new_wp_for_expr(const char *e);

extern unsigned int npc_get_pc(void);
extern uint32_t npc_get_reg(int idx);
extern uint32_t pmem_read(uint32_t raddr, uint32_t pc);
extern uint32_t rom_read(uint32_t pc);

void sdb_set_enabled(int v) {
  sdb_enabled = v;
}

static void sdb_print_help(void) {
  printf("commands:\n");
  printf("  si [N]           step N instructions (default 1)\n");
  printf("  info r [N]       show all registers or register N\n");
  printf("  info w           show watchpoints\n");
  printf("  w EXPR           set watchpoint\n");
  printf("  d N              delete watchpoint\n");
  printf("  x N ADDR         examine memory\n");
  printf("  c                continue\n");
  printf("  q                quit\n");
}

static void sdb_handle_info_r(char *p) {
  p++;
  while (*p == ' ') p++;
  if (*p == '\0') {
    for (int i = 0; i < 32; i++) {
      uint32_t v = npc_get_reg(i);
      printf("x%02d=0x%08x", i, v);
      if (i % 4 == 3) {
        printf("\n");
      } else {
        printf("  ");
      }
    }
    printf("pc = 0x%08x\n", npc_get_pc());
    return;
  }

  int idx = -1;
  if ((*p == 'x' || *p == 'X') && (*(p + 1) >= '0' && *(p + 1) <= '9')) {
    idx = atoi(p + 1);
  } else {
    idx = atoi(p);
  }

  if (idx >= 0 && idx < 32) {
    printf("x%02d = 0x%08x\n", idx, npc_get_reg(idx));
  } else {
    printf("Invalid register '%s'\n", p);
  }
}

static void sdb_handle_info(char *buf) {
  char *p = buf + 4;
  while (*p == ' ') p++;

  if (*p == 'r' || *p == 'R') {
    sdb_handle_info_r(p);
    return;
  }

  if (*p == 'w' || *p == 'W') {
    info_wp();
    return;
  }

  printf("Usage: info r [N] | info w\n");
}

void sdb_after_step(void) {
  if (sdb_print_pc_after_step) {
    unsigned int pc = npc_get_pc();
    printf("pc = 0x%08x\n", pc);

    if (sdb_last_instr_valid) {
      printf("inst= 0x%08x\n", sdb_last_instr);
#if defined(ITRACE) || defined(FTRACE)
  trace_on_instruction(sdb_last_pc, sdb_last_instr);
#endif
      sdb_last_instr_valid = 0;
    }
  }

  if (sdb_si_remaining > 0) {
#if defined(ITRACE) || defined(FTRACE)
    unsigned int pc_now = npc_get_pc();
    uint32_t inst_now = rom_read(pc_now);
  trace_on_instruction(pc_now, inst_now);
#endif

    sdb_si_remaining--;

    if (sdb_si_remaining == 0) {
      sdb_print_pc_after_step = 0;
      sdb_enabled = 1;
    } else if (sdb_si_remaining == 1) {
      unsigned int pc = npc_get_pc();
      sdb_last_pc = pc;
      sdb_last_instr = rom_read(pc);
      sdb_last_instr_valid = 1;
      sdb_print_pc_after_step = 1;
      sdb_enabled = 0;
    } else {
      sdb_print_pc_after_step = 0;
      sdb_last_instr_valid = 0;
      sdb_enabled = 0;
    }
  } else {
    sdb_print_pc_after_step = 0;
  }

#if defined(ITRACE) || defined(FTRACE)
  if (sdb_trace_on_continue && sdb_si_remaining == 0 && !sdb_print_pc_after_step) {
    unsigned int pc_now = npc_get_pc();
    uint32_t inst_now = rom_read(pc_now);
    trace_on_instruction(pc_now, inst_now);
  }
#endif
}

void sdb_init(int argc, char **argv) {
  int batch = 0;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-b") == 0 || strcmp(argv[i], "--batch") == 0) {
      batch = 1;
      break;
    }
  }

  /* When stdin is not a terminal, avoid blocking on readline. */
  if (!isatty(STDIN_FILENO)) batch = 1;

  if (batch) {
    sdb_enabled = 0;
#if defined(ITRACE) || defined(FTRACE)
    sdb_trace_on_continue = 1;
#endif
  }

  printf("sdb: %s\n", sdb_enabled ? "step mode enabled" : "continue mode (sdb disabled)");
  init_wp_pool();
  iringbuf_init(256);
  trace_init();
}

void sdb_poll(void) {
  if (!sdb_enabled) return;
  while (1) {
    char *buf = readline("sdb> ");
    if (buf == NULL) {
      return;
    }
    if (buf[0] != '\0') {
      add_history(buf);
    }
    if (strncmp(buf, "si", 2) == 0 &&
        (buf[2] == '\0' || buf[2] == ' ' || buf[2] == '\t')) {
      char *p = buf + 2;
      while (*p == ' ' || *p == '\t') p++;
      int n = 1;
      if (*p != '\0') {
        n = atoi(p); 
        if (n <= 0) {
          printf("Usage: si [N]   (N must be >= 1)\n");
          free(buf);
          continue;
        }
      }
      if (n == 1) {
        sdb_trace_on_continue = 0;
        unsigned int pc = npc_get_pc();
        sdb_last_pc = pc;
        sdb_last_instr = rom_read(pc);
        sdb_last_instr_valid = 1;
        sdb_print_pc_after_step = 1;
        sdb_si_remaining = 0;
        free(buf);
        return;
      } else {
        sdb_trace_on_continue = 0;
        sdb_si_remaining = n;
        if (n == 2) {
          unsigned int pc = npc_get_pc();
          sdb_last_pc = pc;
          sdb_last_instr = rom_read(pc);
          sdb_last_instr_valid = 1;
          sdb_print_pc_after_step = 1;
        } else {
          sdb_last_instr_valid = 0;
          sdb_print_pc_after_step = 0;
        }

        sdb_enabled = 0;
        free(buf);
        return;
      }
    }

    if (strncmp(buf, "info", 4) == 0) {
      sdb_handle_info(buf);
      free(buf);
      continue;
    }

    if (buf[0] == 'w' && (buf[1] == ' ' || buf[1] == '\0')) {
      if (buf[1] == ' ') {
        const char *expr = buf + 2;
        if (*expr == '\0') {
          printf("Usage: w EXPR\n");
        } else {
          new_wp_for_expr(expr);
        }
      } else {
        printf("Usage: w EXPR\n");
      }
      free(buf);
      continue;
    }

    if (buf[0] == 'd' && (buf[1] == ' ' || buf[1] == '\0')) {
      if (buf[1] == ' ') {
        int no = atoi(buf + 2);
        delete_wp(no);
      } else {
        printf("Usage: d N\n");
      }
      free(buf);
      continue;
    }

    if (buf[0] == 'x' && (buf[1] == ' ' || buf[1] == '\0')) {
      int cnt = 0;
      unsigned int addr = 0;
      if (sscanf(buf, "x %d %x", &cnt, &addr) >= 2) {
        for (int i = 0; i < cnt; i++) {
          uint32_t v = pmem_read(addr + i * 4, npc_get_pc());
          printf("0x%08x: 0x%08x\n", addr + i * 4, v);
        }
      } else {
        printf("Usage: x N ADDR    (e.g. x 4 0x80000000)\n");
      }
      free(buf);
      continue;
    }

    if (buf[0] == 'c' || buf[0] == 'C') {
      sdb_trace_on_continue = 1;
      sdb_enabled = 0;
      free(buf);
      return;
    }

    if (buf[0] == 'q' || buf[0] == 'Q') {
      free(buf);
      printf("sdb: quitting simulator\n");
      exit(0);
    }

    sdb_print_help();
    free(buf);
  }
}

#ifdef __cplusplus
}
#endif
