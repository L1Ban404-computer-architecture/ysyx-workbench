/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <SDL2/SDL.h>
#include <common.h>
#include <device/map.h>
#include <stdint.h>
#include <stdio.h>

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size,
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;
static volatile uint32_t *audio_base = NULL;

void audio_callback(void *userdata, Uint8 *stream, int len) {
  while (audio_base[reg_init] != 1) // 等待初始化完成
    ;
  static uint32_t stream_start = 0;
  memset(stream, 0, len);
  if (audio_base[reg_count] == 0) { // 缓冲区为空时返回
    return;
  }
  len = (len > audio_base[reg_count] ? audio_base[reg_count] : len);
  uint32_t stream_end = stream_start + len;
  audio_base[reg_init] = 0;          // 阻塞队列写入
  if (stream_end > CONFIG_SB_SIZE) { // 跨越缓冲区边缘，分两段写入
    int len1 = CONFIG_SB_SIZE - stream_start;
    int len2 = stream_end - CONFIG_SB_SIZE;
    memcpy(stream, sbuf + stream_start, len1);
    memcpy(stream + len1, sbuf, len2);
    stream_start = len2;
  } else {
    memcpy(stream, sbuf + stream_start, len);
    stream_start = stream_end;
  }
  audio_base[reg_count] = audio_base[reg_count] - len;
  audio_base[reg_init] = 1; // 启动队列写入
}

static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  if (is_write && offset == sizeof(uint32_t) * reg_samples) {
    SDL_AudioSpec s = {
        .freq = audio_base[reg_freq],
        .format = AUDIO_S16SYS, // 使用16位有符号数
        .channels = audio_base[reg_channels],
        .samples = audio_base[reg_samples],
        .callback = (SDL_AudioCallback)audio_callback,
        .userdata = NULL, // 不使用
    };
    SDL_InitSubSystem(SDL_INIT_AUDIO);
    SDL_OpenAudio(&s, NULL);
    SDL_PauseAudio(0);
    audio_base[reg_init] = 1;
  } else if (!is_write && offset == sizeof(uint32_t) * reg_count) {
    SDL_PauseAudio(0);
    printf("READ reg_count: %d\n", audio_base[reg_count]);
  }
}

void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size,
              audio_io_handler);
#else
  add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, (void *)audio_base, space_size,
               audio_io_handler);
#endif

  sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE, NULL);

  audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
  audio_base[reg_count] = 0;
}
