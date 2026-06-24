#ifndef NPC_IRINGBUF_H
#define NPC_IRINGBUF_H

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


void iringbuf_init(size_t capacity);

void iringbuf_push(uint32_t pc, uint32_t inst);

void iringbuf_print(FILE *fp, uint32_t highlight_pc);

/* Free resources */
void iringbuf_close(void);

#ifdef __cplusplus
}
#endif

#endif
