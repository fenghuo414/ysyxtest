#include <cstdint>
#include <fstream>
#include <vector>
#include <iostream>
#include <string>

// ROM 内存
static std::vector<uint32_t> rom_mem;

// ROM 起始地址
static const uint32_t ROM_BASE = 0x80000000;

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

        for(uint8_t i=0;i+3<byte_count;i+=4) {
            uint32_t inst = 0;
            inst |= hex2byte(line.c_str()+9+i*2+0);
            inst |= hex2byte(line.c_str()+9+i*2+2) << 8;
            inst |= hex2byte(line.c_str()+9+i*2+4) << 16;
            inst |= hex2byte(line.c_str()+9+i*2+6) << 24;

            uint32_t full_addr = upper_addr + addr + i;
            if(full_addr < ROM_BASE) continue;
            uint32_t word_addr = (full_addr - ROM_BASE) >> 2;
            if(word_addr >= rom_mem.size()) rom_mem.resize(word_addr+1);
            rom_mem[word_addr] = inst;
        }
    }

    fin.close();
    std::cout << "Loaded ROM: " << rom_mem.size() << " instructions" << std::endl;
}

// 外部接口
extern "C" uint32_t rom_read(uint32_t pc) {
    if(pc < ROM_BASE) return 0x00100073; // ebreak
    uint32_t addr = (pc - ROM_BASE) >> 2;
    if(addr < rom_mem.size()) return rom_mem[addr];
    return 0x00100073; // 超出范围返回 ebreak
}
