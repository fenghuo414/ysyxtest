/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <memory/host.h>
#include <memory/paddr.h>
#include <device/mmio.h>
#include <isa.h>
#include <cpu/cpu.h> 

#if defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

static uint8_t mrom[MROM_SIZE] = {};
static uint8_t sram[SRAM_SIZE] = {};

uint8_t *guest_to_host(paddr_t paddr) {
  if (in_main_pmem(paddr)) {
    return pmem + paddr - CONFIG_MBASE;
  }

  if (in_mrom(paddr)) {
    return mrom + paddr - MROM_BASE;
  }

  if (in_sram(paddr)) {
    return sram + paddr - SRAM_BASE;
  }
  panic("cannot convert invalid guest address " FMT_PADDR, paddr);
  return NULL;
}

paddr_t host_to_guest(uint8_t *haddr) {
  uintptr_t h = (uintptr_t)haddr;
  uintptr_t pmem_begin = (uintptr_t)pmem;
  uintptr_t pmem_end = pmem_begin + CONFIG_MSIZE;
  uintptr_t mrom_begin = (uintptr_t)mrom;
  uintptr_t mrom_end = mrom_begin + MROM_SIZE;
  uintptr_t sram_begin = (uintptr_t)sram;
  uintptr_t sram_end = sram_begin + SRAM_SIZE;
  if (h >= pmem_begin && h < pmem_end) {
    return CONFIG_MBASE + (h - pmem_begin);
  }
  if (h >= mrom_begin && h < mrom_end) {
    return MROM_BASE + (h - mrom_begin);
  }
  if (h >= sram_begin && h < sram_end) {
    return SRAM_BASE + (h - sram_begin);
  }

  panic("cannot convert invalid host address %p", haddr);
  return 0;
}

static void out_of_bound(paddr_t addr) {
#ifdef CONFIG_YSYXSOC
  panic("address = " FMT_PADDR
        " is outside PMEM [" FMT_PADDR ", " FMT_PADDR
        "], MROM [" FMT_PADDR ", " FMT_PADDR
        "] and SRAM [" FMT_PADDR ", " FMT_PADDR
        "] at pc = " FMT_WORD,
        addr,
        PMEM_LEFT, PMEM_RIGHT,
        (paddr_t)MROM_BASE, (paddr_t)(MROM_BASE + MROM_SIZE - 1),
        (paddr_t)SRAM_BASE, (paddr_t)(SRAM_BASE + SRAM_SIZE - 1),
        cpu.pc);
#else
  panic("address = " FMT_PADDR
        " is out of bound of pmem [" FMT_PADDR ", " FMT_PADDR
        "] at pc = " FMT_WORD,
        addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
#endif
}

void init_mem(void) {
#if defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));

  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]",
      PMEM_LEFT, PMEM_RIGHT);

#ifdef CONFIG_YSYXSOC
  memset(mrom, 0, sizeof(mrom));
  memset(sram, 0, sizeof(sram));

  Log(
      "MROM area [" FMT_PADDR ", " FMT_PADDR "]",
      (paddr_t)MROM_BASE,
      (paddr_t)(MROM_BASE + MROM_SIZE - 1)
  );

  Log(
      "SRAM area [" FMT_PADDR ", " FMT_PADDR "]",
      (paddr_t)SRAM_BASE,
      (paddr_t)(SRAM_BASE + SRAM_SIZE - 1)
  );
#endif
}

#ifdef CONFIG_MTRACE
static inline void mtrace_log(const char *op, paddr_t addr, int len, word_t data) {
  if (MTRACE_COND) {
    log_write("[MTRACE] %s addr=" FMT_PADDR " len=%d data=" FMT_WORD " pc=" FMT_WORD "\n",
        op, addr, len, data, cpu.pc);
  }
}
#endif

word_t paddr_read(paddr_t addr, int len) {
  if (in_main_pmem_range(addr, len)) {
    word_t ret = host_read(pmem + addr - CONFIG_MBASE, len);
    IFDEF(CONFIG_MTRACE, mtrace_log("R", addr, len, ret));
    return ret;
  }

  if (in_mrom_range(addr, len)) {
    word_t ret = host_read(mrom + addr - MROM_BASE, len);

    IFDEF(CONFIG_MTRACE,mtrace_log("R", addr, len, ret));

    return ret;
  }

  if (in_sram_range(addr, len)) {
    word_t ret = host_read(sram + addr - SRAM_BASE, len);

    IFDEF( CONFIG_MTRACE,mtrace_log("R", addr, len, ret));

    return ret;
  }

  IFDEF(CONFIG_DEVICE, {
    word_t ret = mmio_read(addr, len);

    IFDEF( CONFIG_MTRACE, mtrace_log("R", addr, len, ret) );

    return ret;
  });

  out_of_bound(addr);
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (in_main_pmem_range(addr, len)) {
    host_write(pmem + addr - CONFIG_MBASE, len, data);
    IFDEF(CONFIG_MTRACE, mtrace_log("W", addr, len, data));
    return;
  }

  if (in_sram_range(addr, len)) {
    host_write(sram + addr - SRAM_BASE, len, data);

    IFDEF(CONFIG_MTRACE, mtrace_log("W", addr, len, data));

    return;
  }

  if (in_mrom_range(addr, len)) {
    panic("write to MROM at " FMT_PADDR, addr);
  }

  IFDEF(CONFIG_DEVICE, { mmio_write(addr, len, data);

    IFDEF(CONFIG_MTRACE, mtrace_log("W", addr, len, data));

    return;
  });

  out_of_bound(addr);
}
