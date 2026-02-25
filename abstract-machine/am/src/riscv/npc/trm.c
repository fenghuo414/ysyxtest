#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdint.h>

extern char _heap_start;
int main(const char *args);

extern char _pmem_start;
#define PMEM_SIZE (128 * 1024 * 1024)
#define PMEM_END  ((uintptr_t)&_pmem_start + PMEM_SIZE)

Area heap = RANGE(&_heap_start, PMEM_END);
static const char mainargs[MAINARGS_MAX_LEN] = TOSTRING(MAINARGS_PLACEHOLDER); 

/* write a byte to NPC serial MMIO at 0x10000000 */
void putch(char ch) {
    volatile char *serial = (volatile char *)0x10000000u;
    *serial = ch;
}

void halt(int code) {
  
    asm volatile(
        "mv a0, %0\n"   
        "ebreak\n"      
        :
        : "r"(code)
        : "a0"
    );
    while(1); 
}

void _trm_init() {
    uint32_t mvendorid = 0;
    uint32_t marchid = 0;
    asm volatile ("csrr %0, mvendorid" : "=r"(mvendorid));
    asm volatile ("csrr %0, marchid" : "=r"(marchid));
    printf("mvendorid = 0x%08x, marchid = %u\n", mvendorid, marchid);

    int ret = main(mainargs);
    halt(ret);
}
