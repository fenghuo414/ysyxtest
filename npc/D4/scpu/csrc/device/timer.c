#include <stdint.h>
#include <time.h>
#include "device.h"

static uint64_t cached_us = 0;

void device_timer_tick(void) {
    const uint32_t RTC_ADDR_LO = 0x10000004u;
    const uint32_t RTC_ADDR_HI = 0x10000008u;

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    /* adjust to local timezone so target RTC appears in local time */
    time_t sec = (time_t)ts.tv_sec;
    struct tm lt = *localtime(&sec);
#if defined(__USE_BSD) || defined(__GLIBC__) || defined(__APPLE__)
    long gmtoff = lt.tm_gmtoff; /* seconds east of UTC */
#else
    /* fallback: assume no offset */
    long gmtoff = 0;
#endif
    cached_us = (uint64_t)(ts.tv_sec + gmtoff) * 1000000ULL + (uint64_t)(ts.tv_nsec / 1000);
    (void)RTC_ADDR_LO;
    (void)RTC_ADDR_HI;
}

uint32_t device_timer_read(uint32_t addr) {
    const uint32_t RTC_ADDR_LO = 0x10000004u;
    const uint32_t RTC_ADDR_HI = 0x10000008u;

    if (addr == RTC_ADDR_LO) return (uint32_t)(cached_us & 0xffffffffu);
    else if (addr == RTC_ADDR_HI) return (uint32_t)(cached_us >> 32);
    else return 0u;
}
