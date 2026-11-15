#define _GNU_SOURCE
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <klib.h>
#include <SDL.h>

static int rfd = -1, wfd = -1;
// count 由应用线程和 SDL 回调共同访问，使用原子内建避免数据竞争。
static int count = 0;

void __am_audio_init() {
  int fds[2];
  int ret = pipe2(fds, O_NONBLOCK);
  assert(ret == 0);
  rfd = fds[0];
  wfd = fds[1];
}

static void audio_play(void *userdata, uint8_t *stream, int len) {
  (void)userdata;
  // 回调只消费管道中实际存在的字节，其余输出补零以避免播放旧数据。
  int available = __atomic_load_n(&count, __ATOMIC_RELAXED);
  int nread = available < len ? available : len;
  int b = 0;
  while (b < nread) {
    int n = read(rfd, stream + b, nread - b);
    if (n > 0) {
      b += n;
    } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
      break;
    } else {
      break;
    }
  }

  __atomic_sub_fetch(&count, b, __ATOMIC_RELAXED);
  if (len > b) {
    memset(stream + b, 0, len - b);
  }
}

static void audio_write(uint8_t *buf, int len) {
  // 非阻塞管道可能短写或返回 EAGAIN，因此始终按剩余区间继续提交。
  int nwrite = 0;
  while (nwrite < len) {
    int n = write(wfd, buf + nwrite, len - nwrite);
    if (n > 0) {
      __atomic_add_fetch(&count, n, __ATOMIC_RELAXED);
      nwrite += n;
    } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
      panic("native audio write failed");
    } else if (n == 0) {
      panic("native audio write made no progress");
    }
  }
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
  SDL_AudioSpec s = {};
  s.freq = ctrl->freq;
  s.format = AUDIO_S16SYS;
  s.channels = ctrl->channels;
  s.samples = ctrl->samples;
  s.callback = audio_play;
  s.userdata = NULL;

  __atomic_store_n(&count, 0, __ATOMIC_RELAXED);
  int ret = SDL_InitSubSystem(SDL_INIT_AUDIO);
  panic_on(ret != 0, SDL_GetError());
  ret = SDL_OpenAudio(&s, NULL);
  panic_on(ret != 0, SDL_GetError());
  SDL_PauseAudio(0);
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  stat->count = __atomic_load_n(&count, __ATOMIC_RELAXED);
}

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {
  int len = ctl->buf.end - ctl->buf.start;
  audio_write(ctl->buf.start, len);
}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  cfg->present = true;
  cfg->bufsize = fcntl(rfd, F_GETPIPE_SZ);
}
