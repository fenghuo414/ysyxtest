#include <cstdint>
#include <cstdio>
#include <ctime>
#include <sys/time.h>
#include "../device/device.h"
#include "../monitor/iringbuf.h"

extern "C" void difftest_set_skip_ref(void);
static const uint32_t MEM_BASE    = 0x80000000u;
static const uint32_t RAM_SIZE    = 128u * 1024u * 1024u;
static const uint32_t MEM_TOP     = MEM_BASE + RAM_SIZE;

static const uint32_t SERIAL_ADDR = 0x10000000u;
static const uint32_t RTC_ADDR_LO = 0x10000004u;
static const uint32_t RTC_ADDR_HI = 0x10000008u;

#define RISCV_EBREAK 0x00100073u


static uint8_t pmem[RAM_SIZE];

static inline bool pmem_addr_ok(uint32_t addr) {

    return (addr >= MEM_BASE) && (addr <= MEM_TOP - 4);
}


extern "C" void mtrace_set_runtime_enabled(int enabled) {
#ifdef MTRACE
    (void)enabled; // TODO: 实现 mtrace 具体逻辑
#else
    (void)enabled;
#endif
}

extern "C" uint32_t get_mem_top(void) {
    return MEM_TOP;
}

extern "C" uint32_t pmem_read(uint32_t raddr, uint32_t pc) {
    uint32_t aligned = raddr & ~0x3u;

    if (aligned == SERIAL_ADDR) {
        difftest_set_skip_ref();
        return device_serial_read(aligned);
    }

    if (aligned == RTC_ADDR_LO || aligned == RTC_ADDR_HI) {
        difftest_set_skip_ref();
        return device_timer_read(aligned);
    }

    if (!pmem_addr_ok(raddr)) {
        printf("[PMEM READ  OUT OF RANGE] raddr=0x%08x pc=0x%08x\n", raddr, pc);
        iringbuf_print(stderr, pc);
        return RISCV_EBREAK;
    }

    uint32_t offset = raddr - MEM_BASE;
    return (uint32_t)pmem[offset]
         | ((uint32_t)pmem[offset + 1] << 8)
         | ((uint32_t)pmem[offset + 2] << 16)
         | ((uint32_t)pmem[offset + 3] << 24);
}

extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask) {
    uint32_t aligned = waddr & ~0x3u;

    if (aligned == SERIAL_ADDR) {
        difftest_set_skip_ref();
        device_serial_write(aligned, wdata, wmask);
        return;
    }

    if (aligned == RTC_ADDR_LO || aligned == RTC_ADDR_HI) {
        return;
    }

    if (!pmem_addr_ok(waddr)) {
        printf("[PMEM WRITE OUT OF RANGE] waddr=0x%08x wdata=0x%08x wmask=0x%02x\n",
               waddr, wdata, (unsigned)wmask);
        iringbuf_print(stderr, 0);
        return;
    }

    uint8_t *p = pmem + (waddr - MEM_BASE);
    if (wmask & 0x1) p[0] = (wdata)       & 0xFFu;
    if (wmask & 0x2) p[1] = (wdata >>  8) & 0xFFu;
    if (wmask & 0x4) p[2] = (wdata >> 16) & 0xFFu;
    if (wmask & 0x8) p[3] = (wdata >> 24) & 0xFFu;
}