#include "iringbuf.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../utils/disasm.h"

typedef struct {
  uint32_t pc;
  uint32_t inst;
  unsigned char bytes[4];
} irb_entry_t;

static irb_entry_t *irb = NULL;
static size_t irb_cap = 0;
static size_t irb_head = 0; 
static size_t irb_count = 0;

void iringbuf_init(size_t capacity) {
  if (capacity == 0) capacity = 32;
  if (irb) return; 
  irb = (irb_entry_t*)malloc(sizeof(irb_entry_t) * capacity);
  if (!irb) return;
  memset(irb, 0, sizeof(irb_entry_t) * capacity);
  irb_cap = capacity;
  irb_head = 0;
  irb_count = 0;
}

void iringbuf_push(uint32_t pc, uint32_t inst) {
  if (!irb) iringbuf_init(32);
  if (!irb) return;
  irb_entry_t *e = &irb[irb_head];
  e->pc = pc;
  e->inst = inst;
  e->bytes[0] = inst & 0xff;
  e->bytes[1] = (inst >> 8) & 0xff;
  e->bytes[2] = (inst >> 16) & 0xff;
  e->bytes[3] = (inst >> 24) & 0xff;
  irb_head = (irb_head + 1) % irb_cap;
  if (irb_count < irb_cap) irb_count++;
}

void iringbuf_print(FILE *fp, uint32_t highlight_pc) {
  static int printed = 0;
  if (printed) {
    return;
  }
  printed = 1;
  if (!fp) fp = stdout;
  if (!irb || irb_count == 0) {
    fprintf(fp, "<iringbuf empty>\n");
    return;
  }
  size_t start = (irb_head + irb_cap - irb_count) % irb_cap;
  for (size_t i = 0; i < irb_count; i++) {
    size_t idx = (start + i) % irb_cap;
    irb_entry_t *e = &irb[idx];
    char asmstr[128] = {0};
    unsigned char code[4];
    code[0] = e->bytes[0]; code[1] = e->bytes[1]; code[2] = e->bytes[2]; code[3] = e->bytes[3];
    disassemble(asmstr, sizeof(asmstr), e->pc, code, 4);
    const char *arrow = (highlight_pc != 0 && highlight_pc == e->pc) ? "--> " : "    ";
    fprintf(fp, "%s0x%08x: %-28s %02x %02x %02x %02x\n",
            arrow, e->pc, asmstr,
            (unsigned)e->bytes[0], (unsigned)e->bytes[1], (unsigned)e->bytes[2], (unsigned)e->bytes[3]);
  }
}

void iringbuf_close(void) {
  if (irb) free(irb);
  irb = NULL;
  irb_cap = 0;
  irb_head = 0;
  irb_count = 0;
}
