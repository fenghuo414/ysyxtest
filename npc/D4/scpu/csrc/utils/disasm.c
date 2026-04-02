/* Lightweight disasm wrapper adapted to use capstone when available.
 * If capstone headers are missing at build time, fall back to printing
 * raw instruction bytes so the project can still compile.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include "disasm.h"

#if defined(__has_include)
#  if __has_include(<capstone/capstone.h>)
#    define HAVE_CAPSTONE 1
#  else
#    define HAVE_CAPSTONE 0
#  endif
#else
#  define HAVE_CAPSTONE 0
#endif

#if defined(ITRACE) && HAVE_CAPSTONE
#include <capstone/capstone.h>

#if defined(__APPLE__)
#define CS_LIB_SUFFIX "5.dylib"
#elif defined(__linux__)
#define CS_LIB_SUFFIX "so.5"
#else
#error "Unsupported platform"
#endif

static size_t (*cs_disasm_dl)(csh handle, const uint8_t *code,
    size_t code_size, uint64_t address, size_t count, cs_insn **insn) = NULL;
static void (*cs_free_dl)(cs_insn *insn, size_t count) = NULL;
static csh handle;
static int capstone_ready = 0;

static void disasm_fallback(char *str, int size, unsigned char *code, int nbyte) {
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
  void *dl_handle = NULL;
  dl_handle = dlopen("libcapstone." CS_LIB_SUFFIX, RTLD_LAZY);
  if (!dl_handle) dl_handle = dlopen("libcapstone.so", RTLD_LAZY);
  if (!dl_handle) {
    return;
  }

  cs_err (*cs_open_dl)(cs_arch arch, cs_mode mode, csh *handle_ptr) = NULL;
  cs_open_dl = (cs_err (*)(cs_arch, cs_mode, csh *))dlsym(dl_handle, "cs_open");

  cs_disasm_dl = (size_t (*)(csh, const uint8_t *, size_t, uint64_t, size_t, cs_insn **))dlsym(dl_handle, "cs_disasm");

  cs_free_dl = (void (*)(cs_insn *, size_t))dlsym(dl_handle, "cs_free");

  if (!cs_open_dl || !cs_disasm_dl || !cs_free_dl) return;

#if defined(CS_ARCH_RISCV) && defined(CS_MODE_RISCV32)
  cs_arch arch = CS_ARCH_RISCV;
  cs_mode mode = (cs_mode)CS_MODE_RISCV32;
#ifdef CS_MODE_RISCVC
  mode = (cs_mode)(mode | CS_MODE_RISCVC);
#endif
  if (cs_open_dl(arch, mode, &handle) == CS_ERR_OK) {
    capstone_ready = 1;
  }
#endif
}

void disassemble(char *str, int size, unsigned long pc, unsigned char *code, int nbyte) {
    if (!capstone_ready) {
        disasm_fallback(str, size, code, nbyte);
        return;
    }
    cs_insn *insn = NULL;
    size_t count = cs_disasm_dl(handle, code, nbyte, pc, 0, &insn);
    if (count == 0) {
        disasm_fallback(str, size, code, nbyte);
        return;
    }
    int ret = snprintf(str, size, "%s", insn->mnemonic);
    if (insn->op_str && insn->op_str[0] != '\0' && ret > 0 && ret < size) {
        snprintf(str + ret, size - ret, "\t%s", insn->op_str);
    }
    cs_free_dl(insn, count);
}

#else

void init_disasm() {
  /* no-op when capstone headers not available */
}

void disassemble(char *str, int size, unsigned long pc, unsigned char *code, int nbyte) {
  /* Fallback: print raw little-endian 32-bit instruction or bytes */
  if (nbyte >= 4) {
    uint32_t w = code[0] | (code[1]<<8) | (code[2]<<16) | (code[3]<<24);
    snprintf(str, size, "0x%08x", w);
  } else {
    char tmp[64] = {0};
    int off = 0;
    for (int i = 0; i < nbyte && off < (int)sizeof(tmp)-3; i++)
      off += snprintf(tmp+off, sizeof(tmp)-off, "%02x ", code[i]);
    snprintf(str, size, "%s", tmp);
  }
}

#endif
