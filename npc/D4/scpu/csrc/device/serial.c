#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "device.h"

uint32_t device_serial_read(uint32_t addr) {
    // serial read returns 0 for now (no input implemented)
    (void)addr;
    return 0u;
}

void device_serial_write(uint32_t addr, uint32_t data, uint8_t wmask) {
    (void)addr;
    for (int i = 0; i < 4; i++) {
        if (wmask & (1u << i)) {
            uint8_t ch = (data >> (8 * i)) & 0xffu;
            putchar((int)ch);
        }
    }
    fflush(stdout);
}
