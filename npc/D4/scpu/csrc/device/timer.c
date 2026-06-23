#include <stdint.h>
#include <time.h>
#include "device.h"

static uint64_t cached_us = 0;

void device_timer_tick(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    cached_us =
        (uint64_t)ts.tv_sec * 1000000ULL +
        (uint64_t)ts.tv_nsec / 1000ULL;
}

uint32_t device_timer_read(uint32_t addr) {
    const uint32_t RTC_ADDR_LO = 0x10000004u;
    const uint32_t RTC_ADDR_HI = 0x10000008u;

    switch (addr) {
        case RTC_ADDR_LO:
            return (uint32_t)(cached_us & 0xffffffffu);

        case RTC_ADDR_HI:
            return (uint32_t)(cached_us >> 32);

        default:
            return 0u;
    }
}