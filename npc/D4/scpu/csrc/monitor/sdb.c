#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "../utils/disasm.h"
#include "trace.h"
#include "iringbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

static int sdb_enabled = 1; // enable step mode by default
static int sdb_print_pc_after_step = 0;
static uint32_t sdb_last_instr = 0;
static int sdb_last_instr_valid = 0;

/* watchpoint API (implemented in watchpoint.c) */
extern void init_wp_pool(void);
extern void check_watchpoints(void);
extern void info_wp(void);
extern void delete_wp(int no);
extern void *new_wp_for_expr(const char *e);

/* allow external trigger to enable monitor */
void sdb_set_enabled(int v) { sdb_enabled = v; }

extern unsigned int npc_get_pc(void);
extern uint32_t npc_get_reg(int idx);
extern uint32_t pmem_read(uint32_t raddr, uint32_t pc);
extern uint32_t rom_read(uint32_t pc);

void sdb_after_step(void) {
  if (!sdb_print_pc_after_step) return;
  sdb_print_pc_after_step = 0;
  unsigned int pc = npc_get_pc();
  printf("pc = 0x%08x\n", pc);
  if (sdb_last_instr_valid) {
    printf("inst= 0x%08x\n", sdb_last_instr);
    {
#ifdef ITRACE
      unsigned char code[4];
      code[0] = sdb_last_instr & 0xff;
      code[1] = (sdb_last_instr >> 8) & 0xff;
      code[2] = (sdb_last_instr >> 16) & 0xff;
      code[3] = (sdb_last_instr >> 24) & 0xff;
      char asmstr[128];
      disassemble(asmstr, sizeof(asmstr), pc, code, 4);
      /* write itrace to separate file */
      itrace_log("pc=0x%08x inst=0x%08x asm=%s\n", pc, sdb_last_instr, asmstr);
      /* simple ftrace: if instruction is call/jump, write to ftrace log */
      if (strncmp(asmstr, "jal", 3) == 0 || strncmp(asmstr, "jalr", 4) == 0) {
        ftrace_log("[FTRACE] %s @ 0x%08x\n", asmstr, pc);
      }
#endif
      sdb_last_instr_valid = 0;
    }
  }
}

void sdb_init(int argc, char **argv) {
  /* default: enabled. allow explicit control from command line */
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--no-step") == 0 || strcmp(argv[i], "--continue") == 0) {
      sdb_enabled = 0;
      printf("sdb: continue mode (sdb disabled)\n");
      return;
    }
    if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--step") == 0) {
      sdb_enabled = 1;
      printf("sdb: step mode enabled\n");
      return;
    }
  }
  printf("sdb: step mode enabled (default)\n");
  init_wp_pool();
#ifdef ITRACE
  init_disasm();
#endif
  /* initialize iringbuf to keep recent instruction history */
  iringbuf_init(256);
  trace_init();
}

void sdb_poll(void) {
  if (!sdb_enabled) return;
  while (1) {
    printf("sdb> "); fflush(stdout);
    char buf[64];
    if (!fgets(buf, sizeof(buf), stdin)) return;
    /* strip trailing newline */
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';

    /* empty or step */
    if (buf[0] == '\0' || strcmp(buf, "s") == 0 || strcmp(buf, "S") == 0) {
      unsigned int pc = npc_get_pc();
      uint32_t inst = rom_read(pc);
      printf("pc = 0x%08x\n", pc);
      printf("inst= 0x%08x\n", inst);
      return; /* step: return to advance simulation */
    }
    if (strcmp(buf, "si") == 0 || strcmp(buf, "SI") == 0) {
      unsigned int pc = npc_get_pc();
      sdb_last_instr = rom_read(pc);
      sdb_last_instr_valid = 1;
      sdb_print_pc_after_step = 1;
      return;
    }

   
    if (strncmp(buf, "info", 4) == 0) {
      char *p = buf + 4;
      while (*p == ' ') p++;
      if (*p == 'r' || *p == 'R') {
        p++;
        while (*p == ' ') p++;
        if (*p == '\0') {
          for (int i = 0; i < 32; i++) {
            uint32_t v = npc_get_reg(i);
            printf("x%02d=0x%08x", i, v);
            if (i % 4 == 3) printf("\n"); else printf("  ");
          }
          uint32_t pc = npc_get_pc();
          printf("pc = 0x%08x\n", pc);
          continue; 
        } else {
         
          int idx = -1;
          if ((*p == 'x' || *p == 'X') && (*(p+1) >= '0' && *(p+1) <= '9')) {
            idx = atoi(p+1);
          } else {
            idx = atoi(p);
          }
          if (idx >=0 && idx < 32) {
            uint32_t v = npc_get_reg(idx);
            printf("x%02d = 0x%08x\n", idx, v);
            continue;
          } else {
            printf("Invalid register '%s'\n", p);
            continue;
          }
        }
      }
    }

  
    if (strncmp(buf, "info", 4) == 0) {
      char *p = buf + 4;
      while (*p == ' ') p++;
      if (*p == 'w' || *p == 'W') {
        info_wp();
        continue;
      }
    }


    if (buf[0] == 'w' && (buf[1] == ' ' || buf[1] == '\0')) {
      if (buf[1] == ' ') {
        const char *expr = buf + 2;
        if (!new_wp_for_expr(expr)) {
       
        }
      } else {
        printf("Usage: w EXPR\n");
      }
      continue;
    }

   
    if (buf[0] == 'd' && (buf[1] == ' ' || buf[1] == '\0')) {
      if (buf[1] == ' ') {
        int no = atoi(buf + 2);
        delete_wp(no);
      } else {
        printf("Usage: d N\n");
      }
      continue;
    }

    if (buf[0] == 'x' && (buf[1] == ' ' || buf[1] == '\0')) {
      int cnt = 0;
      unsigned int addr = 0;
      if (sscanf(buf, "x %d %x", &cnt, &addr) >= 2) {
        for (int i = 0; i < cnt; i++) {
          uint32_t v = pmem_read(addr + i*4, npc_get_pc());
          printf("0x%08x: 0x%08x\n", addr + i*4, v);
        }
      } else {
        printf("Usage: x N ADDR    (e.g. x 4 0x80000000)\n");
      }
      continue; 
    }

    
    if (buf[0] == 'c' || buf[0] == 'C') {
      sdb_enabled = 0;
      return; 
    }

 
    if (buf[0] == 'q' || buf[0] == 'Q') {
      printf("sdb: quitting simulator\n");
      exit(0);
    }

    printf("commands: <enter>/s=step, si=step+print, info r, c=continue, q=quit\n");
    continue;
  }
}

#ifdef __cplusplus
}
#endif

