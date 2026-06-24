#include <stdio.h>
#include <stdint.h>
#include "disasm.h"

#if defined(ITRACE) || defined(FTRACE)
#include <capstone/capstone.h>

static csh handle;
static int capstone_ready = 0;
#endif

static void disasm_fallback(char *str, int size, const unsigned char *code, int nbyte) {
  if (nbyte >= 4) {
    uint32_t w = (uint32_t)code[0]
               | ((uint32_t)code[1] << 8)
               | ((uint32_t)code[2] << 16)
               | ((uint32_t)code[3] << 24);
    snprintf(str, size, "0x%08x", w);
  } else {
    char tmp[64] = {0};
    int off = 0;
    for (int i = 0; i < nbyte && off < (int)sizeof(tmp) - 3; i++) {
      off += snprintf(tmp + off, sizeof(tmp) - off, "%02x ", code[i]);
    }
    snprintf(str, size, "%s", tmp);
  }
}

void init_disasm() {
#if defined(ITRACE) || defined(FTRACE)

/* Capstone 5.0+ 才支持 RISC-V，低版本直接用 fallback */
#ifdef CS_ARCH_RISCV
  cs_arch arch = CS_ARCH_RISCV;
  cs_mode mode = CS_MODE_RISCV32;
#ifdef CS_MODE_RISCVC
  mode = (cs_mode)(mode | CS_MODE_RISCVC);
#endif
  capstone_ready = (cs_open(arch, mode, &handle) == CS_ERR_OK);
#else
  /* Capstone < 5.0，不支持 RISC-V，降级到 disasm_fallback */
  capstone_ready = 0;
#endif

#endif /* ITRACE || FTRACE */
}

void disassemble(char *str, int size, unsigned long pc, unsigned char *code, int nbyte) {
#if defined(ITRACE) || defined(FTRACE)
  if (capstone_ready) {
    cs_insn *insn = NULL;
    size_t count = cs_disasm(handle, code, nbyte, pc, 1, &insn);
    if (count > 0) {
      int ret = snprintf(str, size, "%s", insn[0].mnemonic);
      if (insn[0].op_str[0] != '\0' && ret > 0 && ret < size) {
        snprintf(str + ret, size - ret, "\t%s", insn[0].op_str);
      }
      cs_free(insn, count);
      return;
    }
  }
#else
  (void)pc;
#endif

  disasm_fallback(str, size, code, nbyte);
}