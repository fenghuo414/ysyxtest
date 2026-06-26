#include <stdio.h>
#include <stdlib.h>
#include "monitor/iringbuf.h"

static int g_trap_hit = 0;
static int g_trap_code = 0;
static int g_trap_pc = 0;

extern "C" void npc_trap(int code,int pc) {
    g_trap_hit = 1;
    g_trap_code = code;
    g_trap_pc = pc;

    printf("\n===== NPC HALT =====\n");
    printf("Halt code = %d\n", code);
    printf("pc = 0x%08x\n", pc);
    printf("===================\n");
    if (code != 0) {
        fprintf(stderr, "iringbuf:\n");
        iringbuf_print(stderr, (uint32_t)pc);
    }
}

extern "C" int npc_has_trap(void) {
    return g_trap_hit;
}

extern "C" int npc_get_trap_code(void) {
    return g_trap_code;
}

extern "C" int npc_get_trap_pc(void) {
    return g_trap_pc;
}

extern "C" void npc_clear_trap(void) {
    g_trap_hit = 0;
    g_trap_code = 0;
    g_trap_pc = 0;
}
