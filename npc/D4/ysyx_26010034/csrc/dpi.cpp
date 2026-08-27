#include <cassert>
#include <cstdint>
#include <stdio.h>
#include <stdlib.h>
#include "monitor/iringbuf.h"

static constexpr uint32_t MROM_BASE = 0x20000000u;
static constexpr size_t MROM_SIZE = 0x1000u;
static constexpr uint32_t FLASH_BASE = 0x30000000u;
static constexpr size_t FLASH_SIZE = 0x01000000u;

static int g_trap_hit = 0;
static int g_trap_code = 0;
static int g_trap_pc = 0;
static int g_trap_illegal = 0;
static int g_commit_pending = 0;
static uint32_t g_commit_pc = 0;
static uint32_t g_commit_npc = MROM_BASE;
static int g_commit_skip_ref = 0;
static uint32_t g_commit_regs[32] = {};

static uint8_t g_mrom[MROM_SIZE] = {};
static uint8_t flash[FLASH_SIZE] = {};
static size_t g_mrom_image_size = 0;
static size_t flash_image_size = 0;

extern "C" const uint8_t *mrom_data(void) {
    return g_mrom;
}

extern "C" size_t mrom_image_size(void) {
    return g_mrom_image_size;
}

extern "C" void npc_commit(
    int pc, int npc, int skip_ref,
    int gpr0,  int gpr1,  int gpr2,  int gpr3,
    int gpr4,  int gpr5,  int gpr6,  int gpr7,
    int gpr8,  int gpr9,  int gpr10, int gpr11,
    int gpr12, int gpr13, int gpr14, int gpr15,
    int gpr16, int gpr17, int gpr18, int gpr19,
    int gpr20, int gpr21, int gpr22, int gpr23,
    int gpr24, int gpr25, int gpr26, int gpr27,
    int gpr28, int gpr29, int gpr30, int gpr31
) {
    if (g_commit_pending) {
        fprintf(stderr, "npc: unconsumed instruction commit\n");
        exit(EXIT_FAILURE);
    }

    const int regs[32] = {
        gpr0,  gpr1,  gpr2,  gpr3,  gpr4,  gpr5,  gpr6,  gpr7,
        gpr8,  gpr9,  gpr10, gpr11, gpr12, gpr13, gpr14, gpr15,
        gpr16, gpr17, gpr18, gpr19, gpr20, gpr21, gpr22, gpr23,
        gpr24, gpr25, gpr26, gpr27, gpr28, gpr29, gpr30, gpr31
    };

    g_commit_pc = static_cast<uint32_t>(pc);
    g_commit_npc = static_cast<uint32_t>(npc);
    g_commit_skip_ref = skip_ref != 0;
    for (int i = 0; i < 32; i++) {
        g_commit_regs[i] = static_cast<uint32_t>(regs[i]);
    }
    g_commit_pending = 1;
}

extern "C" int npc_take_commit(
    uint32_t *pc,
    uint32_t *npc,
    uint32_t *regs,
    int *skip_ref
) {
    if (!g_commit_pending) {
        return 0;
    }

    *pc = g_commit_pc;
    *npc = g_commit_npc;
    *skip_ref = g_commit_skip_ref;
    for (int i = 0; i < 32; i++) {
        regs[i] = g_commit_regs[i];
    }

    g_commit_pending = 0;
    return 1;
}

extern "C" uint32_t npc_get_pc(void) {
    return g_commit_npc;
}

extern "C" uint32_t npc_get_reg(int idx) {
    if (idx < 0 || idx >= 32) {
        return 0;
    }
    return g_commit_regs[idx];
}

extern "C" void init_mrom(const char *filename) {
   
}

extern "C" void init_flash(const char *filename) {
 FILE *fp = fopen(filename, "rb");
    if (fp == nullptr) {
        fprintf(stderr, "Failed to open FLASH image: %s\n", filename);
        exit(EXIT_FAILURE);
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fprintf(stderr, "Failed to seek FLASH image: %s\n", filename);
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    long file_size = ftell(fp);
    if (file_size < 0 || static_cast<size_t>(file_size) > FLASH_SIZE) {
        fprintf(stderr,
                "FLASH image is too large: %ld bytes, maximum is %zu bytes\n",
                file_size, FLASH_SIZE);
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    rewind(fp);

    flash_image_size = static_cast<size_t>(file_size);

    size_t read_size =
        fread(flash, 1, flash_image_size, fp);

    fclose(fp);

    if (read_size != flash_image_size) {
        fprintf(stderr, "Failed to read complete FLASH image\n");
        exit(EXIT_FAILURE);
    }

    printf("Loaded FLASH image: %zu bytes at 0x%08x\n",flash_image_size, FLASH_BASE);
}

extern "C" void flash_read(int32_t addr, int32_t *data) {
    uint32_t offset = static_cast<uint32_t>(addr) & ~0x3u;
    if (offset > FLASH_SIZE - 4) {
        fprintf(stderr, "FLASH read out of range: addr=0x%08x\n", static_cast<uint32_t>(addr));
        *data = 0;
        return;
    }
    uint32_t value =
        static_cast<uint32_t>(flash[offset]) |
        (static_cast<uint32_t>(flash[offset + 1]) << 8) |
        (static_cast<uint32_t>(flash[offset + 2]) << 16) |
        (static_cast<uint32_t>(flash[offset + 3]) << 24);

    *data = static_cast<int32_t>(value);
}

extern "C" void mrom_read(int32_t addr, int32_t *data) {
    
}

extern "C" void npc_trap(int code,int pc) {
    g_trap_hit = 1;
    g_trap_code = code;
    g_trap_pc = pc;
    g_trap_illegal = 0;

    printf("\n===== NPC HALT =====\n");
    printf("Halt code = %d\n", code);
    printf("pc = 0x%08x\n", pc);
    printf("===================\n");
    if (code != 0) {
        fprintf(stderr, "iringbuf:\n");
        iringbuf_print(stderr, (uint32_t)pc);
    }
}

extern "C" void npc_illegal_inst(int pc) {
    g_trap_hit = 1;
    g_trap_code = 0;
    g_trap_pc = pc;
    g_trap_illegal = 1;

    printf("\n===== NPC ILLEGAL INSTRUCTION =====\n");
    printf("pc = 0x%08x\n", pc);
    printf("====================================\n");
    fprintf(stderr, "iringbuf:\n");
    iringbuf_print(stderr, (uint32_t)pc);
}

extern "C" int npc_has_trap(void) {
    return g_trap_hit;
}

extern "C" int npc_get_trap_code(void) {
    return g_trap_code;
}

extern "C" int npc_get_trap_pc(void) {
    return g_trap_pc;
}

extern "C" int npc_trap_is_illegal(void) {
    return g_trap_illegal;
}

extern "C" void npc_clear_trap(void) {
    g_trap_hit = 0;
    g_trap_code = 0;
    g_trap_pc = 0;
    g_trap_illegal = 0;
}
