#ifndef NPC_TRACE_H
#define NPC_TRACE_H

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void trace_init(void);
void trace_close(void);
void trace_set_elf(const char *elf_path);
void trace_on_instruction(uint32_t pc, uint32_t inst);
void itrace_log(const char *fmt, ...);
void mtrace_log(const char *fmt, ...);
void ftrace_log(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
