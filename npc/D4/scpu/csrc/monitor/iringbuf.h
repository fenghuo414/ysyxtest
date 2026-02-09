#ifndef NPC_IRINGBUF_H
#define NPC_IRINGBUF_H

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize ring buffer with given capacity (number of entries). */
void iringbuf_init(size_t capacity);

/* Push one executed instruction (pc and 32-bit encoded inst). */
void iringbuf_push(uint32_t pc, uint32_t inst);

/* Print the contents of ring buffer to given FILE. If `highlight_pc` is
   non-zero, mark that entry with an arrow. */
void iringbuf_print(FILE *fp, uint32_t highlight_pc);

/* Free resources */
void iringbuf_close(void);

#ifdef __cplusplus
}
#endif

#endif
