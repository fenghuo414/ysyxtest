#ifndef DISASM_H
#define DISASM_H

#ifdef __cplusplus
extern "C" {
#endif

void init_disasm(void);
void disassemble(char *str, int size, unsigned long pc, unsigned char *code, int nbyte);

#ifdef __cplusplus
}
#endif

#endif
