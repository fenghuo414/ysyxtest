#include <am.h>
#include <nemu.h>

static uint64_t boot_time = 0;

static uint64_t read_rtc() {
  uint32_t lo, hi;
  hi = *(volatile uint32_t *)(RTC_ADDR + 4);  // 先读+4,触发rtc_io_handler刷新时间
  lo = *(volatile uint32_t *)(RTC_ADDR + 0);  // 再读+0,取到与hi配套的低32位
  return ((uint64_t)hi << 32) | lo;
}

void __am_timer_init() {
  boot_time = read_rtc();
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  uptime->us = read_rtc() - boot_time;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour   = 0;
  rtc->day    = 0;
  rtc->month  = 0;
  rtc->year   = 1900;
}