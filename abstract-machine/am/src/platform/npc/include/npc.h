#ifndef NPC_H__
#define NPC_H__

#include <stdint.h>
#include <klib-macros.h>
#include <riscv/riscv.h>

/* Terminate NPC simulation and pass the return code in a0. */
#define npc_trap(code) asm volatile("mv a0, %0; ebreak" : : "r"(code))

/* Physical memory. */
#define PMEM_BASE 0x80000000u
#define PMEM_SIZE (128u * 1024u * 1024u)

extern char _pmem_start;
#define PMEM_END ((uintptr_t)&_pmem_start + PMEM_SIZE)

/*
 * NPC MMIO layout.
 *
 * The first three registers match the devices already implemented by NPC.
 * KBD/VGA/FB reserve the interface used by the minimal keyboard and display
 * implementation.  A pixel in the framebuffer is a 32-bit 0x00RRGGBB value.
 */
#define DEVICE_BASE 0x10000000u
#define MMIO_BASE   DEVICE_BASE

#define SERIAL_PORT (DEVICE_BASE + 0x0000u)
#define SERIAL_ADDR SERIAL_PORT

#define RTC_ADDR_LO (DEVICE_BASE + 0x0004u)
#define RTC_ADDR_HI (DEVICE_BASE + 0x0008u)
#define RTC_ADDR    RTC_ADDR_LO

#define KBD_ADDR    (DEVICE_BASE + 0x000cu)
#define VGACTL_ADDR (DEVICE_BASE + 0x0100u) /* width[31:16], height[15:0] */
#define SYNC_ADDR   (VGACTL_ADDR + 0x0004u)

#define FB_ADDR     0x11000000u
#define FB_SIZE     0x00200000u

#define KEYDOWN_MASK 0x8000u

#define NPC_PADDR_SPACE                    \
  RANGE(&_pmem_start, PMEM_END),           \
  RANGE(FB_ADDR, FB_ADDR + FB_SIZE),       \
  RANGE(MMIO_BASE, MMIO_BASE + 0x1000u)

typedef uintptr_t PTE;

#define PGSIZE 4096

#endif
