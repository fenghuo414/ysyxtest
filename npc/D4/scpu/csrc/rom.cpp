#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <iostream>
#include <string>
#include "monitor/iringbuf.h"


static const uint32_t ROM_BASE  = 0x80000000u;
#define RISCV_EBREAK 0x00100073u   // ebreak 指令，用于越界时返回


static std::vector<uint32_t> rom_mem;

static uint8_t hex2byte(const char *s) {
    char buf[3] = {s[0], s[1], '\0'};
    char *end   = nullptr;
    long val    = strtol(buf, &end, 16);
    if (end != buf + 2) {
        std::cerr << "[ROM] Invalid hex chars: " << s[0] << s[1] << std::endl;
        exit(1);
    }
    return static_cast<uint8_t>(val);
}

static void rom_mem_write_byte(uint32_t full_addr, uint8_t byte) {
    if (full_addr < ROM_BASE) return;

    uint32_t offset      = full_addr - ROM_BASE;
    uint32_t word_addr   = offset >> 2;
    uint32_t byte_offset = offset & 0x3u;

    if (word_addr >= rom_mem.size())
        rom_mem.resize(word_addr + 1, 0);

    uint32_t shift = byte_offset * 8;
    rom_mem[word_addr] = (rom_mem[word_addr] & ~(0xFFu << shift))
                       | (static_cast<uint32_t>(byte) << shift);
}


void init_rom(const char *filename) {
    std::ifstream fin(filename);
    if (!fin.is_open()) {
        std::cerr << "[ROM] Failed to open: " << filename << std::endl;
        exit(1);
    }

    rom_mem.clear();
    rom_mem.reserve(1024); 

    std::string line;
    uint32_t upper_addr = 0; 

    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        if (line[0] != ':') {
            std::cerr << "[ROM] Invalid line: " << line << std::endl;
            exit(1);
        }

        const char *p    = line.c_str() + 1;
        uint8_t  byte_count = hex2byte(p);      p += 2;
        uint16_t addr       = (hex2byte(p) << 8) | hex2byte(p + 2); p += 4;
        uint8_t  rec_type   = hex2byte(p);      p += 2;

        switch (rec_type) {
            case 0x01: 
                goto done;

            case 0x04: 
                upper_addr = ((uint32_t)hex2byte(p) << 24)
                           | ((uint32_t)hex2byte(p + 2) << 16);
                break;

            case 0x00: 
                for (uint8_t i = 0; i < byte_count; i++) {
                    uint8_t  byte      = hex2byte(p + i * 2);
                    uint32_t full_addr = upper_addr + addr + i;
                    rom_mem_write_byte(full_addr, byte);
                }
                break;

            default:  
                break;
        }
    }
done:
    std::cout << "[ROM] Loaded " << rom_mem.size()
              << " words (" << rom_mem.size() * 4 << " bytes) from "
              << filename << std::endl;
}


extern "C" uint32_t rom_read(uint32_t pc) {
    if (pc < ROM_BASE) {
        iringbuf_push(pc, RISCV_EBREAK);
        return RISCV_EBREAK;
    }

    uint32_t word_addr = (pc - ROM_BASE) >> 2;
    if (word_addr < rom_mem.size()) {
        uint32_t inst = rom_mem[word_addr];
        iringbuf_push(pc, inst);
        return inst;
    }

    iringbuf_push(pc, RISCV_EBREAK);
    return RISCV_EBREAK;
}


extern "C" size_t rom_image_size(void) {
    return rom_mem.size() * 4u;
}