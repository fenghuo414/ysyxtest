#include <cstdint>
#include <cstdio>

#include <ctime>
#include <sys/time.h>

static const uint32_t MEM_BASE = 0x80000000;
static const uint32_t RAM_SIZE =  64*1024*1024; 
static uint8_t pmem[RAM_SIZE];                 


extern "C" uint32_t get_mem_top() {
    return MEM_BASE + RAM_SIZE;
}

extern "C" uint32_t pmem_read(uint32_t raddr, uint32_t pc) {

    const uint32_t SERIAL_ADDR = 0x10000000u;
    const uint32_t RTC_ADDR_LO = 0x10000004u; /* low 32 bits of microseconds */
    const uint32_t RTC_ADDR_HI = 0x10000008u; /* high 32 bits */

    uint32_t aligned = raddr & ~0x3u;
    if (aligned == SERIAL_ADDR) {
        /* reading from serial MMIO: return 0 */
        return 0;
    }
    if (aligned == RTC_ADDR_LO || aligned == RTC_ADDR_HI) {
        struct timespec ts;

        clock_gettime(CLOCK_REALTIME, &ts);
        uint64_t us = (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)(ts.tv_nsec / 1000);
        if (aligned == RTC_ADDR_LO) return (uint32_t)(us & 0xffffffffu);
        else return (uint32_t)(us >> 32);
    }

    if(raddr < MEM_BASE || raddr + 3 >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM READ OUT OF RANGE] raddr=0x%x, pc=0x%x\n", raddr, pc);
        return 0x00100073; // ebreak
    }
    uint32_t offset = raddr - MEM_BASE;
    uint32_t val = pmem[offset] | (pmem[offset+1]<<8) | (pmem[offset+2]<<16) | (pmem[offset+3]<<24);
    return val;
}


extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask) {
    
    const uint32_t SERIAL_ADDR = 0x10000000u;

    uint32_t aligned = waddr & ~0x3u;
    if (aligned == SERIAL_ADDR) {
     
        for (int i = 0; i < 4; i++) {
            if (wmask & (1u << i)) {
                uint8_t ch = (wdata >> (8 * i)) & 0xffu;
                putchar((int)ch);
            }
        }
        fflush(stdout);
        return;
    }

    if(waddr < MEM_BASE || waddr + 3 >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM WRITE OUT OF RANGE] waddr=0x%x wdata=0x%x wmask=0x%x\n",
               waddr, wdata, (int)wmask);
        return;
    }
    uint32_t offset = waddr - MEM_BASE;
    uint8_t *p = pmem + offset;
    if(wmask & 0x1) p[0] = wdata & 0xff;
    if(wmask & 0x2) p[1] = (wdata >> 8) & 0xff;
    if(wmask & 0x4) p[2] = (wdata >> 16) & 0xff;
    if(wmask & 0x8) p[3] = (wdata >> 24) & 0xff;
}
 