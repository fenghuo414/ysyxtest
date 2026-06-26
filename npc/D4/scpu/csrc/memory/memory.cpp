#include <cstdint>
#include <cstdio>

#include <ctime>
#include <sys/time.h>
#include "../device/device.h"

extern "C" void difftest_set_skip_ref(void);

static const uint32_t MEM_BASE = 0x80000000;
static const uint32_t RAM_SIZE = 128*1024*1024;
static uint8_t pmem[RAM_SIZE];                 

extern "C" void mtrace_set_runtime_enabled(int enabled) {
    (void)enabled;
}

extern "C" uint32_t get_mem_top() {
    return MEM_BASE + RAM_SIZE;
}

// 根据字节使能 mask（约定从 bit0 开始连续置位：0001/0011/1111）算出本次访问的实际宽度。
// mask 为 0（没有传宽度信息的旧调用方）时退化为按整字(4字节)处理，保持向后兼容。
static inline int mask_width(uint8_t m) {
    for (int i = 3; i >= 0; i--)
        if (m & (1u << i)) return i + 1;
    return 0;
}

extern "C" uint32_t pmem_read(uint32_t raddr, uint8_t rmask) {

    const uint32_t SERIAL_ADDR = 0x10000000u;
    const uint32_t RTC_ADDR_LO = 0x10000004u;
    const uint32_t RTC_ADDR_HI = 0x10000008u;

    uint32_t aligned = raddr & ~0x3u;
    if (aligned == SERIAL_ADDR) {
        difftest_set_skip_ref();
        return device_serial_read(aligned);
    }
    if (aligned == RTC_ADDR_LO || aligned == RTC_ADDR_HI) {
        difftest_set_skip_ref();
        return device_timer_read(aligned);
    }

    int width = mask_width(rmask);
    if (width == 0) width = 4;

    // 按实际访问宽度（1/2/4字节）判断越界，而不是固定按 4 字节校验：
    // 否则 lbu/lh 落在有效内存最后 1~3 个字节时会被误判越界，
    // 并且原来无条件读 offset..offset+3 在越界时还会真的读出 pmem 数组之外。
    if (raddr < MEM_BASE || raddr + (uint32_t)(width - 1) >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM READ OUT OF RANGE] raddr=0x%x width=%d\n", raddr, width);
        return 0x00100073;  // ebreak，触发 npc_trap 后由 dpi.cpp 统一打印 iringbuf
    }
    uint32_t offset = raddr - MEM_BASE;
    uint32_t val = 0;
    for (int i = 0; i < width; i++)
        val |= ((uint32_t)pmem[offset + i]) << (8 * i);
    return val;
}


extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask) {
    const uint32_t SERIAL_ADDR = 0x10000000u;

    uint32_t aligned = waddr & ~0x3u;
    if (aligned == SERIAL_ADDR) {
        difftest_set_skip_ref();
        device_serial_write(aligned, wdata, wmask);
        return;
    }

    int width = mask_width(wmask);
    if (width == 0) width = 4;

    if (waddr < MEM_BASE || waddr + (uint32_t)(width - 1) >= MEM_BASE + RAM_SIZE) {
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
 