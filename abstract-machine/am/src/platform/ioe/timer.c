#include <am.h>
#include <am_platform.h>

#if CONFIG_HAS_DEVICE_CLINT
static uintptr_t mtime_address(void) {
  return (uintptr_t)CONFIG_DEVICE_CLINT_BASE +
         (uintptr_t)CONFIG_DEVICE_CLINT_MTIME_OFFSET;
}

static uint64_t read_mtime(void) {
  uintptr_t address = mtime_address();
  uint32_t high_before;
  uint32_t low;
  uint32_t high_after;

  // RV32 无法原子读取 64 位 mtime。如果低位读取期间高位变化，
  // 重试可避免把回卷前的高位与回卷后的低位拼在一起。
  do {
    high_before = mmio_read32(address + sizeof(uint32_t));
    low = mmio_read32(address);
    high_after = mmio_read32(address + sizeof(uint32_t));
  } while (high_before != high_after);

  return ((uint64_t)high_after << 32) | low;
}
#endif

void __am_timer_config(AM_TIMER_CONFIG_T *cfg) {
  *cfg = (AM_TIMER_CONFIG_T) {0};
#if CONFIG_HAS_DEVICE_CLINT
  cfg->present = true;
#endif
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  // CLINT 只提供 uptime timebase，不提供日历时钟。
  *rtc = (AM_TIMER_RTC_T) {0};
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  *uptime = (AM_TIMER_UPTIME_T) {0};
#if CONFIG_HAS_DEVICE_CLINT
  const uint64_t frequency = CONFIG_DEVICE_CLINT_MTIME_FREQ_HZ;
  const uint64_t ticks = read_mtime();
  const uint64_t seconds = ticks / frequency;
  const uint64_t subticks = ticks % frequency;

  // 先拆出整秒，避免 ticks * 1000000 在除法前提前溢出。
  uptime->us = seconds * 1000000ull +
               subticks * 1000000ull / frequency;
#endif
}
