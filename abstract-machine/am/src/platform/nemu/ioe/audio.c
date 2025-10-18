#include "riscv/riscv.h"
#include <am.h>
#include <klib.h>
#include <nemu.h>
#include <stdint.h>
#include <string.h>

#define AUDIO_FREQ_ADDR (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR (AUDIO_ADDR + 0x14)

void __am_audio_init() {}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  cfg->present = true;
  cfg->bufsize = inl(AUDIO_SBUF_SIZE_ADDR);
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
  outw(AUDIO_FREQ_ADDR, ctrl->freq);
  outw(AUDIO_CHANNELS_ADDR, ctrl->channels);
  outw(AUDIO_SAMPLES_ADDR, ctrl->samples);
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  stat->count = inl(AUDIO_COUNT_ADDR);
}

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {
  // 等待初始化完成
  volatile bool init = inl(AUDIO_INIT_ADDR);
  while (!init)
    init = inl(AUDIO_INIT_ADDR);
  static uint32_t offset = 0;
  uint32_t size = inl(AUDIO_SBUF_SIZE_ADDR);
  uint32_t len = ctl->buf.end - ctl->buf.start;
  uint32_t new_offset = offset + len;
  // 等待缓冲区满时等待
  volatile uint32_t count = inl(AUDIO_COUNT_ADDR);
  while (count + len > size) {
    count = inl(AUDIO_COUNT_ADDR);
    int cnt = 0;
    cnt++;
    if (cnt % 100 == 0)
      printf("READ reg_count: %d\n", count);
    // break;
  }
  outl(AUDIO_INIT_ADDR, 0); // 阻塞队列读取
  if (new_offset > size) {
    uint32_t len1 = size - offset;
    uint32_t len2 = new_offset - size;
    memcpy((void *)AUDIO_SBUF_ADDR + offset, ctl->buf.start, len1);
    memcpy((void *)AUDIO_SBUF_ADDR, ctl->buf.start + len1, len2);
    offset = len2;
  } else {
    memcpy((void *)AUDIO_SBUF_ADDR + offset, ctl->buf.start, len);
    offset = new_offset;
  }
  outl(AUDIO_COUNT_ADDR, count + len);
  outl(AUDIO_INIT_ADDR, 1); // 启动队列读取
}
