#include <stdio.h>
#include <stdlib.h>

extern "C" void npc_trap(int code,int pc) {
    printf("\n===== NPC HALT =====\n");
    printf("Halt code = %d\n", code);
    printf("pc = 0x%08x\n", pc);
  
    printf("===================\n");
   
    exit(code);
}
