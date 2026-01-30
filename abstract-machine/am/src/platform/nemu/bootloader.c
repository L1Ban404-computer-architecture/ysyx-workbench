#include <stdint.h>

__attribute__((section(".entry._bootloader"), used)) void _bootloader() {
  // 复制 .text 段从 FLASH 到 PSRAM
  extern char _text_load[], _text[], _etext[];
  uint32_t *d = (uint32_t *)_text;
  uint32_t *s = (uint32_t *)_text_load;
  uint32_t *end = (uint32_t *)_etext;
  // while (d < end)
  //   *d++ = *s++;

  // 复制 .rodata 段从 FLASH 到 PSRAM
  extern char _rodata_load[], _rodata_start[], _rodata_end[];
  d = (uint32_t *)_rodata_start;
  s = (uint32_t *)_rodata_load;
  end = (uint32_t *)_rodata_end;
  while (d < end)
    *d++ = *s++;

  // 复制 .data 段从 FLASH 到 PSRAM
  extern char _data_load[], _data[], _edata[];
  d = (uint32_t *)_data;
  s = (uint32_t *)_data_load;
  end = (uint32_t *)_edata;
  while (d < end)
    *d++ = *s++;

  // 清零 .bss 段
  extern char _bss_start[], _bss_end[];
  d = (uint32_t *)_bss_start;
  end = (uint32_t *)_bss_end;
  while (d < end)
    *d++ = 0;
}