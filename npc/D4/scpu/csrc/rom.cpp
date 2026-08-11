#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include "monitor/iringbuf.h"
#include "monitor/trace.h"

static const uint32_t ROM_BASE = 0x80000000;
static size_t image_size = 0;

extern "C" uint32_t pmem_read(uint32_t raddr, uint8_t rmask);
extern "C" void pmem_write(uint32_t waddr, uint32_t wdata, uint8_t wmask);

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

void init_rom(const char* filename) {
    std::ifstream fin(filename);
    if(!fin.is_open()) {
        std::cerr << "Failed to open ROM file: " << filename << std::endl;
        exit(1);
    }

    image_size = 0;

    std::string line;
    uint32_t upper_addr = 0; 
    while(std::getline(fin, line)) {
        if(line.empty()) continue;
        if(line[0] != ':') {
            std::cerr << "Invalid line in ROM file: " << line << std::endl;
            exit(1);
        }
        uint8_t byte_count = hex2byte(line.c_str()+1);
        uint16_t addr     = (hex2byte(line.c_str()+3) << 8) | hex2byte(line.c_str()+5);
        uint8_t rec_type  = hex2byte(line.c_str()+7);

        if(rec_type == 0x01) break; 
        if(rec_type == 0x04) {   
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

            size_t loaded_end = static_cast<size_t>(full_addr - ROM_BASE) + 1u;
            if(loaded_end > image_size) image_size = loaded_end;
        }
    }

    fin.close();
    image_size = (image_size + 3u) & ~static_cast<size_t>(3u);
    std::cout << "Loaded image: " << image_size << " bytes" << std::endl;
}

extern "C" uint32_t rom_read(uint32_t pc) {
    return pmem_read(pc, 0x0f);
}

extern "C" void rom_trace_fetch(uint32_t pc, uint32_t inst) {
    iringbuf_push(pc, inst);
    trace_on_instruction(pc, inst);
}

extern "C" size_t rom_image_size(void) {
    return image_size;
}
