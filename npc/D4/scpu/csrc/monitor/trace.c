#include "trace.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../utils/disasm.h"
#include "ftrace.h"
#include "iringbuf.h"

#ifdef __cplusplus
extern "C" uint32_t npc_get_reg(int idx);
#else
extern uint32_t npc_get_reg(int idx);
#endif

static FILE *trace_fp = NULL;

#if defined(ITRACE) || defined(MTRACE) || defined(FTRACE)
static int trace_enabled = 1;
#else
static int trace_enabled = 0;
#endif

void trace_init(void) {
#if defined(ITRACE) || defined(FTRACE)
  init_disasm();
#endif
  /* Lazy open: create trace.log only when the first trace line is emitted. */
}

void trace_close(void) {
  if (trace_fp) { fclose(trace_fp); trace_fp = NULL; }
  iringbuf_close();
}

void trace_set_elf(const char *elf_path) {
#ifdef FTRACE
  ftrace_load_elf(elf_path);
#else
  (void)elf_path;
#endif
}

void trace_on_instruction(uint32_t pc_now, uint32_t inst_now) {
#ifdef ITRACE
  itrace_log("pc=0x%08x inst=0x%08x\n", pc_now, inst_now);
#endif

#ifdef FTRACE
  uint32_t opcode = inst_now & 0x7f;
  uint32_t funct3 = (inst_now >> 12) & 0x7;
  uint32_t rd = (inst_now >> 7) & 0x1f;
  uint32_t rs1 = (inst_now >> 15) & 0x1f;
  int32_t imm_i = ((int32_t)inst_now) >> 20;
  int32_t imm_j = ((inst_now >> 31) ? 0xfff00000 : 0) |
                  (((inst_now >> 21) & 0x3ff) << 1) |
                  (((inst_now >> 20) & 0x1) << 11) |
                  (((inst_now >> 12) & 0xff) << 12) |
                  (((inst_now >> 31) & 0x1) << 20);
  int is_jal = (opcode == 0x6f);
  int is_jalr = (opcode == 0x67) && (funct3 == 0x0);

  if (is_jal || is_jalr) {
    uint32_t target = is_jal ? (pc_now + (uint32_t)imm_j)
                             : ((npc_get_reg((int)rs1) + (uint32_t)imm_i) & ~1u);

    unsigned char code[4];
    code[0] = inst_now & 0xff;
    code[1] = (inst_now >> 8) & 0xff;
    code[2] = (inst_now >> 16) & 0xff;
    code[3] = (inst_now >> 24) & 0xff;
    char asmstr[128];
    disassemble(asmstr, sizeof(asmstr), pc_now, code, 4);

    uint32_t t_start = 0, t_end = 0;
    const char *t_name = ftrace_find_func(target, &t_start, &t_end);
    const uint32_t t_off = (t_name && target >= t_start) ? (target - t_start) : 0;

    uint32_t c_start = 0, c_end = 0;
    const char *c_name = ftrace_find_func(pc_now, &c_start, &c_end);
    const uint32_t c_off = (c_name && pc_now >= c_start) ? (pc_now - c_start) : 0;

    int is_call = (rd == 1);
    int is_ret = (is_jalr && rd == 0 && rs1 == 1 && imm_i == 0);

    if (is_ret) {
      if (c_name) {
        ftrace_log("ret  %s+0x%x @ 0x%08x -> 0x%08x\n", c_name, c_off, pc_now, target);
      } else {
        ftrace_log("ret  @ 0x%08x -> 0x%08x\n", pc_now, target);
      }
    } else if (is_call) {
      if (t_name) {
        ftrace_log("call %s+0x%x @ 0x%08x -> 0x%08x\n", t_name, t_off, pc_now, target);
      } else {
        ftrace_log("call %s @ 0x%08x -> 0x%08x\n", asmstr, pc_now, target);
      }
    } else {
      if (t_name) {
        ftrace_log("jmp  %s+0x%x @ 0x%08x -> 0x%08x\n", t_name, t_off, pc_now, target);
      } else {
        ftrace_log("jmp  %s @ 0x%08x -> 0x%08x\n", asmstr, pc_now, target);
      }
    }
  }
#endif
}

static void vlog_with_tag(const char *tag, const char *fmt, va_list ap) {
  if (!trace_enabled) return;

  FILE *fp = trace_fp;
  if (!fp) {
    trace_fp = fopen("trace.log", "w");
    fp = trace_fp;
  }

  if (!fp) {
    /* fallback to stdout if not opened */
    fprintf(stdout, "%s ", tag);
    vfprintf(stdout, fmt, ap);
    fflush(stdout);
    return;
  }

  fprintf(fp, "%s ", tag);
  vfprintf(fp, fmt, ap);
  fflush(fp);
}

void itrace_log(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vlog_with_tag("[ITRACE]", fmt, ap);
  va_end(ap);
}

void mtrace_log(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vlog_with_tag("[MTRACE]", fmt, ap);
  va_end(ap);
}

void ftrace_log(const char *fmt, ...) {
  const char *real_fmt = fmt;
  /* Backward-compatible guard: avoid duplicated [FTRACE] tag in output. */
  if (real_fmt && strncmp(real_fmt, "[FTRACE]", 8) == 0) {
    real_fmt += 8;
    if (*real_fmt == ' ') real_fmt++;
  }

  va_list ap;
  va_start(ap, fmt);
  vlog_with_tag("[FTRACE]", real_fmt, ap);
  va_end(ap);
}
