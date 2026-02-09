#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// serial device
uint32_t device_serial_read(uint32_t addr);
void device_serial_write(uint32_t addr, uint32_t data, uint8_t wmask);

// timer device (returns low or high 32 bits depending on addr)
uint32_t device_timer_read(uint32_t addr);
void device_timer_tick(void);

#ifdef __cplusplus
}
#endif
