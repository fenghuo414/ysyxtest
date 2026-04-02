#ifndef NPC_FTRACE_H
#define NPC_FTRACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ftrace_load_elf(const char *elf_path);
const char *ftrace_find_func(uint32_t addr, uint32_t *start, uint32_t *end);

#ifdef __cplusplus
}
#endif

#endif
