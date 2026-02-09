#include <cstdint>
#include <cstdio>

#include <ctime>
#include <sys/time.h>
#include "../device/device.h"
#include "../monitor/iringbuf.h"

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
        /* delegate serial MMIO read to device layer */
        return device_serial_read(aligned);
    }
    if (aligned == RTC_ADDR_LO || aligned == RTC_ADDR_HI) {
        return device_timer_read(aligned);
    }

    if(raddr < MEM_BASE || raddr + 3 >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM READ OUT OF RANGE] raddr=0x%x, pc=0x%x\n", raddr, pc);
        /* print recent instruction history to help debugging */
        iringbuf_print(stderr, pc);
        return 0x00100073; // ebreak
    }
    uint32_t offset = raddr - MEM_BASE;
    uint32_t val = pmem[offset] | (pmem[offset+1]<<8) | (pmem[offset+2]<<16) | (pmem[offset+3]<<24);
#ifdef MTRACE
    extern void mtrace_log(const char *fmt, ...);
    mtrace_log("[MTRACE] R addr=0x%08x val=0x%08x pc=0x%08x\n", raddr, val, pc);
#endif
    return val;
}


extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask) {
    const uint32_t SERIAL_ADDR = 0x10000000u;

    uint32_t aligned = waddr & ~0x3u;
    if (aligned == SERIAL_ADDR) {
        /* delegate serial MMIO write to device layer */
        device_serial_write(aligned, wdata, wmask);
        return;
    }

    if(waddr < MEM_BASE || waddr + 3 >= MEM_BASE + RAM_SIZE) {
         printf("[PMEM WRITE OUT OF RANGE] waddr=0x%x wdata=0x%x wmask=0x%x\n",
             waddr, wdata, (int)wmask);
         iringbuf_print(stderr, 0);
        return;
    }
    uint32_t offset = waddr - MEM_BASE;
    uint8_t *p = pmem + offset;
    if(wmask & 0x1) p[0] = wdata & 0xff;
    if(wmask & 0x2) p[1] = (wdata >> 8) & 0xff;
    if(wmask & 0x4) p[2] = (wdata >> 16) & 0xff;
    if(wmask & 0x8) p[3] = (wdata >> 24) & 0xff;
#ifdef MTRACE
    extern void mtrace_log(const char *fmt, ...);
    mtrace_log("[MTRACE] W addr=0x%08x data=0x%08x mask=0x%x\n", waddr, wdata, (int)wmask);
#endif
}
 