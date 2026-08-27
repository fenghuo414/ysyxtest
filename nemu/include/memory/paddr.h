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

#ifndef __MEMORY_PADDR_H__
#define __MEMORY_PADDR_H__

#include <common.h>

#define MROM_BASE 0x20000000u
#define MROM_SIZE 0x1000u

#define SRAM_BASE 0x0f000000u
#define SRAM_SIZE 0x2000u

#define PMEM_LEFT  ((paddr_t)CONFIG_MBASE)
#define PMEM_RIGHT ((paddr_t)CONFIG_MBASE + CONFIG_MSIZE - 1)

#ifdef CONFIG_YSYXSOC
# define RESET_VECTOR MROM_BASE
#else
# define RESET_VECTOR (PMEM_LEFT + CONFIG_PC_RESET_OFFSET)
#endif

static inline bool in_main_pmem(paddr_t addr) {
  return addr - CONFIG_MBASE < CONFIG_MSIZE;
}

static inline bool in_mrom(paddr_t addr) {
#ifdef CONFIG_YSYXSOC
  return addr - MROM_BASE < MROM_SIZE;
#else
  return false;
#endif
}

static inline bool in_sram(paddr_t addr) {
#ifdef CONFIG_YSYXSOC
  return addr - SRAM_BASE < SRAM_SIZE;
#else
  return false;
#endif
}

static inline bool in_main_pmem_range(paddr_t addr, size_t len) {
  return len > 0 && len <= CONFIG_MSIZE && in_main_pmem(addr) &&
         (size_t)(addr - CONFIG_MBASE) <= CONFIG_MSIZE - len;
}

static inline bool in_mrom_range(paddr_t addr, size_t len) {
  return len > 0 && len <= MROM_SIZE && in_mrom(addr) &&
         (size_t)(addr - MROM_BASE) <= MROM_SIZE - len;
}

static inline bool in_sram_range(paddr_t addr, size_t len) {
  return len > 0 && len <= SRAM_SIZE && in_sram(addr) &&
         (size_t)(addr - SRAM_BASE) <= SRAM_SIZE - len;
}

static inline bool in_pmem_range(paddr_t addr, size_t len) {
  return in_main_pmem_range(addr, len) ||
         in_mrom_range(addr, len) || in_sram_range(addr, len);
}

/* convert the guest physical address in the guest program to host virtual address in NEMU */
uint8_t* guest_to_host(paddr_t paddr);
/* convert the host virtual address in NEMU to guest physical address in the guest program */
paddr_t host_to_guest(uint8_t *haddr);

static inline bool in_pmem(paddr_t addr) {
  return in_main_pmem(addr) || in_mrom(addr) || in_sram(addr);
}

word_t paddr_read(paddr_t addr, int len);
void paddr_write(paddr_t addr, int len, word_t data);

#endif
