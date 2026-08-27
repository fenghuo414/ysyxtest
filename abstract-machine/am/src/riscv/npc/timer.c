#include <am.h>
#include </home/miss/ysyx-workbench/abstract-machine/am/src/riscv/riscv.h>



static inline uint64_t read_time(uint32_t lo_addr) {
  uint32_t hi = inl(lo_addr + 4);
  uint32_t lo = inl(lo_addr + 0);
  return ((uint64_t)hi << 32) | (uint64_t)lo;
}

void __am_timer_init() {
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  const uint32_t RTC_ADDR_LO = 0x0200bff8u;
  uint64_t us = read_time(RTC_ADDR_LO);
  uptime->us = us;
}


static void civil_from_days(int64_t z, int *y, int *m, int *d) {
  z += 719468;
  int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  int64_t doe = z - era * 146097;         
  int64_t yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365; 
  int64_t yy = yoe + era * 400;
  int64_t doy = doe - (365*yoe + yoe/4 - yoe/100);
  int64_t mp = (5*doy + 2) / 153;
  int64_t dd = doy - (153*mp + 2)/5 + 1;
  int64_t mm = mp + (mp < 10 ? 3 : -9);
  yy += (mm <= 2);
  *y = (int)yy;
  *m = (int)mm;
  *d = (int)dd;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  const uint32_t RTC_ADDR_LO = 0x10000004u;
  uint64_t us = read_time(RTC_ADDR_LO);
  uint64_t secs = us / 1000000ULL;
  uint64_t rem = secs % 86400ULL;
  int hour = (int)(rem / 3600ULL);
  int minute = (int)((rem % 3600ULL) / 60ULL);
  int second = (int)(rem % 60ULL);

  int year, month, day;
  int64_t days = (int64_t)(secs / 86400ULL);
  civil_from_days(days, &year, &month, &day);

  rtc->second = second;
  rtc->minute = minute;
  rtc->hour   = hour;
  rtc->day    = day;
  rtc->month  = month;
  rtc->year   = year;
}
