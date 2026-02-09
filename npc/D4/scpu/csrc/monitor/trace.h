#ifndef NPC_TRACE_H
#define NPC_TRACE_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void trace_init(void);
void trace_close(void);
void itrace_log(const char *fmt, ...);
void mtrace_log(const char *fmt, ...);
void ftrace_log(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
