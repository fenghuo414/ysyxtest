#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


uint32_t device_serial_read(uint32_t addr);
void device_serial_write(uint32_t addr, uint32_t data, uint8_t wmask);

uint32_t device_timer_read(uint32_t addr);
void device_timer_tick(void);

#ifdef __cplusplus
}
#endif
