#include <cstdint>
#include <cstdio>

static const uint32_t MEM_BASE = 0x80000000;
static const uint32_t RAM_SIZE = 32*1024*1024; // 32 MB
static uint8_t pmem[RAM_SIZE];                 // RAM

// 外部接口：返回 RAM 高地址，用作栈指针初始化
extern "C" uint32_t get_mem_top() {
    return MEM_BASE + RAM_SIZE;
}

// PMEM 读
extern "C" uint32_t pmem_read(uint32_t raddr) {
    if(raddr < MEM_BASE || raddr >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM READ OUT OF RANGE] raddr=0x%x\n", raddr);
        return 0x00100073; // ebreak
    }
    uint32_t offset = raddr - MEM_BASE;
    offset &= ~0x3u; // 对齐到 4 字节
    return *(uint32_t*)(pmem + offset);
}

// PMEM 写
extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask) {
    if(waddr < MEM_BASE || waddr >= MEM_BASE + RAM_SIZE) {
        printf("[PMEM WRITE OUT OF RANGE] waddr=0x%x wdata=0x%x wmask=0x%x\n",
               waddr, wdata, (int)wmask);
        return;
    }
    uint32_t offset = waddr - MEM_BASE;
    offset &= ~0x3u; // 对齐到 4 字节
    uint8_t *p = pmem + offset;
    if(wmask & 0x1) p[0] = wdata & 0xff;
    if(wmask & 0x2) p[1] = (wdata >> 8) & 0xff;
    if(wmask & 0x4) p[2] = (wdata >> 16) & 0xff;
    if(wmask & 0x8) p[3] = (wdata >> 24) & 0xff;
}
