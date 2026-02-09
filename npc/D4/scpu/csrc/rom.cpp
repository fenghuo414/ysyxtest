#include <cstdint>
#include <fstream>
#include <vector>
#include <iostream>
#include <string>
#include "monitor/iringbuf.h"
#ifdef ITRACE
#include "monitor/trace.h"
#include "utils/disasm.h"
#endif


static std::vector<uint32_t> rom_mem;

static const uint32_t ROM_BASE = 0x80000000;

extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask);

// Helper: convert 2 hex chars to a byte
static uint8_t hex2byte(const char* s) {
    uint8_t val = 0;
    for(int i=0;i<2;i++) {
        val <<= 4;
        if(s[i]>='0' && s[i]<='9') val += s[i]-'0';
        else if(s[i]>='A' && s[i]<='F') val += s[i]-'A'+10;
        else if(s[i]>='a' && s[i]<='f') val += s[i]-'a'+10;
        else {
            std::cerr << "Invalid hex char: " << s[i] << std::endl;
            exit(1);
        }
    }
    return val;
}

// 初始化 ROM
void init_rom(const char* filename) {
    std::ifstream fin(filename);
    if(!fin.is_open()) {
        std::cerr << "Failed to open ROM file: " << filename << std::endl;
        exit(1);
    }

    rom_mem.clear();

    std::string line;
    uint32_t upper_addr = 0; // 高 16 位
    while(std::getline(fin, line)) {
        if(line.empty()) continue;
        if(line[0] != ':') {
            std::cerr << "Invalid line in ROM file: " << line << std::endl;
            exit(1);
        }

        uint8_t byte_count = hex2byte(line.c_str()+1);
        uint16_t addr     = (hex2byte(line.c_str()+3) << 8) | hex2byte(line.c_str()+5);
        uint8_t rec_type  = hex2byte(line.c_str()+7);

        if(rec_type == 0x01) break; // EOF
        if(rec_type == 0x04) {      // Extended Linear Address
            upper_addr = (hex2byte(line.c_str()+9) << 8) | hex2byte(line.c_str()+11);
            upper_addr <<= 16;
            continue;
        }
        if(rec_type != 0x00) continue; // skip other types

        for(uint8_t i=0;i<byte_count;i++) {
            uint8_t byte = hex2byte(line.c_str()+9+i*2);
            uint32_t full_addr = upper_addr + addr + i;
            if(full_addr < ROM_BASE) continue;

            pmem_write(full_addr, byte, 0x1);

            uint32_t word_addr = (full_addr - ROM_BASE) >> 2;
            uint32_t byte_offset = (full_addr - ROM_BASE) & 0x3;
            if(word_addr >= rom_mem.size()) rom_mem.resize(word_addr+1);
            uint32_t shift = byte_offset * 8;
            rom_mem[word_addr] = (rom_mem[word_addr] & ~(0xffu << shift)) | (static_cast<uint32_t>(byte) << shift);
        }
    }

    fin.close();
    std::cout << "Loaded ROM: " << rom_mem.size() << " instructions" << std::endl;
}

// 外部接口
extern "C" uint32_t rom_read(uint32_t pc) {
    if(pc < ROM_BASE) return 0x00100073; 
    uint32_t addr = (pc - ROM_BASE) >> 2;
    if(addr < rom_mem.size()) {
        uint32_t inst = rom_mem[addr];
        iringbuf_push(pc, inst);
#ifdef ITRACE
        {
            unsigned char code[4];
            code[0] = inst & 0xff;
            code[1] = (inst >> 8) & 0xff;
            code[2] = (inst >> 16) & 0xff;
            code[3] = (inst >> 24) & 0xff;
            char asmstr[128];
            disassemble(asmstr, sizeof(asmstr), pc, code, 4);
            itrace_log("pc=0x%08x inst=0x%08x asm=%s\n", pc, inst, asmstr);
        }
#endif
        return inst;
    }
    /* If PC outside ROM, still record access in iringbuf and return ebreak */
    iringbuf_push(pc, 0);
#ifdef ITRACE
    itrace_log("pc=0x%08x inst=<invalid>\n", pc);
#endif
    return 0x00100073;
}

extern "C" size_t rom_image_size(void) {
    return rom_mem.size() * 4u;
}
