#include "difftest.h"
#include "monitor/iringbuf.h"
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DIFFTEST_TO_DUT, DIFFTEST_TO_REF };

static void (*ref_difftest_memcpy)(uint32_t addr, void *buf, size_t n, bool direction) = NULL;
static void (*ref_difftest_regcpy)(void *dut, bool direction) = NULL;
static void (*ref_difftest_exec)(uint64_t n) = NULL;
static void (*ref_difftest_raise_intr)(uint64_t NO) = NULL;
static void (*ref_difftest_init)(int) = NULL;

static int difftest_enabled = 0;
static int difftest_ref_synced = 0;
static int difftest_skip_ref = 0;

static void dump_regs(const uint32_t *regs) {
  static const char *names[32] = {
      "0",  "ra", "sp", "gp", "tp", "t0", "t1", "t2",
      "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
      "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
      "s8", "s9", "s10","s11","t3", "t4", "t5", "t6"
  };
  for (int i = 0; i < NPC_GPR_NUM; i++) {
    fprintf(stderr, "%-3s = 0x%08x\n", names[i], regs[i]);
  }
}

extern "C" uint32_t pmem_read(uint32_t raddr, uint8_t rmask);
extern "C" size_t rom_image_size(void);

static void npc_memcpy_from_pmem(uint32_t addr, void *buf, size_t n) {
  uint8_t *dst = (uint8_t *)buf;
  for (size_t i = 0; i < n; i += 4) {
    uint32_t val = pmem_read(addr + (uint32_t)i, 0xF);  // 整字读，用满 mask
    size_t remain = n - i;
    size_t copy = remain < 4 ? remain : 4;
    memcpy(dst + i, &val, copy);
  }
}

void difftest_init(const char *ref_so, size_t img_size) {
  if (!ref_so || ref_so[0] == '\0') {
    return;
  }

  void *handle = dlopen(ref_so, RTLD_LAZY);
  if (!handle) {
    fprintf(stderr, "difftest: failed to open %s: %s\n", ref_so, dlerror());
    return;
  }

  ref_difftest_memcpy = (void (*)(uint32_t, void *, size_t, bool))dlsym(handle, "difftest_memcpy");
  ref_difftest_regcpy = (void (*)(void *, bool))dlsym(handle, "difftest_regcpy");
  ref_difftest_exec = (void (*)(uint64_t))dlsym(handle, "difftest_exec");
  ref_difftest_raise_intr = (void (*)(uint64_t))dlsym(handle, "difftest_raise_intr");
  ref_difftest_init = (void (*)(int))dlsym(handle, "difftest_init");

  assert(ref_difftest_memcpy && ref_difftest_regcpy && ref_difftest_exec && ref_difftest_raise_intr && ref_difftest_init);

  ref_difftest_init(0);

  if (img_size == 0) {
    img_size = rom_image_size();
  }
  if (img_size > 0) {

    size_t copy_size = (img_size + 0xFFFFu) & ~(size_t)0xFFFFu;
    void *buf = malloc(copy_size);
    assert(buf);
    npc_memcpy_from_pmem(0x80000000u, buf, copy_size);
    ref_difftest_memcpy(0x80000000u, buf, copy_size, DIFFTEST_TO_REF);
    free(buf);
  }

  difftest_enabled = 1;
  difftest_ref_synced = 0;
}

int difftest_is_enabled(void) {
  return difftest_enabled;
}

extern "C" void difftest_set_skip_ref(void) {
  difftest_skip_ref = 1;
}

void difftest_step(uint32_t pc, uint32_t npc, const uint32_t *regs) {
  if (!difftest_enabled) return;

  if (!difftest_ref_synced) {
    npc_cpu_state_t dut_boot = {0};
    dut_boot.pc = (pc >= 0x80000000u) ? pc : 0x80000000u;
    ref_difftest_regcpy(&dut_boot, DIFFTEST_TO_REF);
    difftest_ref_synced = 1;
  }

  npc_cpu_state_t dut = {0};
  for (int i = 0; i < NPC_GPR_NUM; i++) {
    dut.gpr[i] = regs[i];
  }
  dut.pc = npc;

  if (difftest_skip_ref) {
    ref_difftest_regcpy(&dut, DIFFTEST_TO_REF);
    difftest_skip_ref = 0;
    return;
  }

  ref_difftest_exec(1);

  npc_cpu_state_t ref = {0};
  ref_difftest_regcpy(&ref, DIFFTEST_TO_DUT);

  if (ref.pc != dut.pc) {
    fprintf(stderr, "difftest: pc mismatch @0x%08x ref=0x%08x dut=0x%08x\n", pc, ref.pc, dut.pc);
    dump_regs(dut.gpr);
    fprintf(stderr, "iringbuf:\n");
    iringbuf_print(stderr, pc);
    exit(1);
  }
  for (int i = 0; i < NPC_GPR_NUM; i++) {
    if (ref.gpr[i] != dut.gpr[i]) {
      fprintf(stderr, "difftest: gpr[%d] mismatch @0x%08x ref=0x%08x dut=0x%08x\n",
              i, pc, ref.gpr[i], dut.gpr[i]);
      dump_regs(dut.gpr);
      fprintf(stderr, "iringbuf:\n");
      iringbuf_print(stderr, pc);
      exit(1);
    }
  }
}
