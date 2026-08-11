#ifndef NPC_DIFFTEST_H
#define NPC_DIFFTEST_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NPC_GPR_NUM
#define NPC_GPR_NUM 32
#endif

typedef struct {
  uint32_t gpr[NPC_GPR_NUM];
  uint32_t pc;
} npc_cpu_state_t;

void difftest_init(const char *ref_so, size_t img_size);
void difftest_step(uint32_t pc, uint32_t npc, const uint32_t *regs);
int difftest_is_enabled(void);
void difftest_set_skip_ref(void);

#ifdef __cplusplus
}
#endif

#endif
