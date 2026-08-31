#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdint.h>

extern char _heap_start;
extern char _heap_end;

int main(const char *args);

Area heap = RANGE(&_heap_start, &_heap_end);
static const char mainargs[MAINARGS_MAX_LEN] = TOSTRING(MAINARGS_PLACEHOLDER); 

/* write a byte to NPC serial MMIO at 0x10000000 */
void putch(char ch) {
    volatile uint8_t *uart = (volatile uint8_t *)0x10000000u;
    while ((uart[5] & (1u << 5)) == 0) {
    }

    uart[0] = (uint8_t)ch;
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

#define UART_REG(n) (*(volatile uint8_t *)(0x10000000u + (n)))

static void uart_init() {
    uint16_t div =0x0009;

    UART_REG(3) = 0x83;       
    UART_REG(1) = div >> 8;  
    UART_REG(0) = div;        
    UART_REG(3) = 0x03;       
}

void _trm_init() {
    uart_init();
    uint32_t mvendorid = 0;
    uint32_t marchid = 0;
    asm volatile ("csrr %0, mvendorid" : "=r"(mvendorid));
    asm volatile ("csrr %0, marchid" : "=r"(marchid));
    printf("mvendorid = 0x%08x, marchid = 0x%08x", mvendorid, marchid);
    int ret = main(mainargs);
    halt(ret);
}
