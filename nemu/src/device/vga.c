#include "local.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#if CONFIG_HAS_DEVICE_VGA
#include <SDL.h>

enum {
  SCREEN_WIDTH = 640,
  SCREEN_HEIGHT = 480,
  BYTES_PER_PIXEL = sizeof(uint32_t),
  FRAMEBUFFER_SIZE = SCREEN_WIDTH * SCREEN_HEIGHT * BYTES_PER_PIXEL,
  // 控制寄存器的高 16 位是宽度，低 16 位是高度。
  CONTROL_VALUE = (SCREEN_WIDTH << 16) | SCREEN_HEIGHT,
};

static int sdl_error(const char *operation) {
  fprintf(stderr, "riscv-nemu VGA: %s failed: %s\n", operation, SDL_GetError());
  return EIO;
}

static bool present(Vga *vga) {
  const uint8_t *framebuffer =
      vga->bytes + CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET;
  if (SDL_UpdateTexture(vga->texture, NULL, framebuffer,
                        SCREEN_WIDTH * BYTES_PER_PIXEL) != 0)
    return false;
  if (SDL_RenderClear(vga->renderer) != 0)
    return false;
  if (SDL_RenderCopy(vga->renderer, vga->texture, NULL, NULL) != 0)
    return false;
  SDL_RenderPresent(vga->renderer);
  return true;
}

static AccessStatus vga_read(void *opaque, uint32_t offset, unsigned len,
                             word_t *data) {
  const Vga *vga = opaque;
  *data = 0;
  for (unsigned i = 0; i < len; ++i) {
    const uint32_t current = offset + i;
    uint8_t byte;
    if (mmio_register_byte(current, CONFIG_DEVICE_VGA_CONTROL_OFFSET)) {
      unsigned shift = (current - CONFIG_DEVICE_VGA_CONTROL_OFFSET) * 8;
      byte = (uint8_t)(CONTROL_VALUE >> shift);
    } else if (mmio_register_byte(current, CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      unsigned shift = (current - CONFIG_DEVICE_VGA_SYNC_OFFSET) * 8;
      byte = (uint8_t)((word_t)vga->sync_pending >> shift);
    } else {
      byte = vga->bytes[current];
    }
    *data |= (word_t)byte << (8 * i);
  }
  return ACCESS_OK;
}

static AccessStatus vga_write(void *opaque, uint32_t offset, unsigned len,
                              word_t data) {
  Vga *vga = opaque;
  bool sync_touched = false;
  bool sync_nonzero = false;
  for (unsigned i = 0; i < len; ++i) {
    const uint32_t current = offset + i;
    const uint8_t byte = (uint8_t)(data >> (8 * i));
    if (mmio_register_byte(current, CONFIG_DEVICE_VGA_CONTROL_OFFSET))
      continue;
    if (mmio_register_byte(current, CONFIG_DEVICE_VGA_SYNC_OFFSET)) {
      sync_touched = true;
      sync_nonzero |= byte != 0;
    } else {
      vga->bytes[current] = byte;
    }
  }
  // 同步寄存器写非零值请求下次刷新，写零则撤销。
  if (sync_touched)
    vga->sync_pending = sync_nonzero;
  return ACCESS_OK;
}
#endif

int vga_init(Vga *vga, AddressSpace *space, DeviceMode mode) {
#if CONFIG_HAS_DEVICE_VGA
  const uint64_t framebuffer = CONFIG_DEVICE_VGA_FRAMEBUFFER_OFFSET;
  const uint64_t control = CONFIG_DEVICE_VGA_CONTROL_OFFSET;
  const uint64_t sync = CONFIG_DEVICE_VGA_SYNC_OFFSET;
  if (framebuffer % _Alignof(word_t) != 0 || control % _Alignof(word_t) != 0 ||
      sync % _Alignof(word_t) != 0 ||
      !mmio_offset_fits(CONFIG_DEVICE_VGA_SIZE, framebuffer,
                        FRAMEBUFFER_SIZE) ||
      !mmio_offset_fits(CONFIG_DEVICE_VGA_SIZE, control, sizeof(word_t)) ||
      !mmio_offset_fits(CONFIG_DEVICE_VGA_SIZE, sync, sizeof(word_t)) ||
      mmio_ranges_overlap(framebuffer, FRAMEBUFFER_SIZE, control,
                          sizeof(word_t)) ||
      mmio_ranges_overlap(framebuffer, FRAMEBUFFER_SIZE, sync,
                          sizeof(word_t)) ||
      mmio_ranges_overlap(control, sizeof(word_t), sync, sizeof(word_t))) {
    return EINVAL;
  }
  if (mode == DEVICE_REPLAY) {
    return mmio_map_replay(space, CONFIG_DEVICE_VGA_BASE,
                           CONFIG_DEVICE_VGA_SIZE, vga);
  }

  vga->bytes = calloc(1, CONFIG_DEVICE_VGA_SIZE);
  if (vga->bytes == NULL)
    return ENOMEM;
  int rc = mmio_map(space, CONFIG_DEVICE_VGA_BASE, CONFIG_DEVICE_VGA_SIZE,
                    MEM_READ | MEM_WRITE, vga_read, vga_write, vga);
  if (rc != 0)
    return rc;

  if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    return sdl_error("SDL_InitSubSystem");
  vga->video_initialized = true;
  vga->window = SDL_CreateWindow("RISCV-NEMU VGA", SDL_WINDOWPOS_CENTERED,
                                 SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH,
                                 SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
  if (vga->window == NULL)
    return sdl_error("SDL_CreateWindow");

  // 软件渲染避免宿主缺少 GLX 时探测 OpenGL 导致的 X11 错误。
  vga->renderer = SDL_CreateRenderer(vga->window, -1, SDL_RENDERER_SOFTWARE);
  if (vga->renderer == NULL)
    return sdl_error("SDL_CreateRenderer");
  vga->texture =
      SDL_CreateTexture(vga->renderer, SDL_PIXELFORMAT_ARGB8888,
                        SDL_TEXTUREACCESS_STATIC, SCREEN_WIDTH, SCREEN_HEIGHT);
  if (vga->texture == NULL)
    return sdl_error("SDL_CreateTexture");
  if (SDL_SetRenderDrawColor(vga->renderer, 0, 0, 0, 0xff) != 0) {
    return sdl_error("SDL_SetRenderDrawColor");
  }
  if (!present(vga))
    return sdl_error("initial screen update");
#else
  (void)vga;
  (void)space;
  (void)mode;
#endif
  return 0;
}

void vga_destroy(Vga *vga) {
#if CONFIG_HAS_DEVICE_VGA
  // 逆序释放 SDL 资源，兼容初始化中途失败。
  if (vga->texture != NULL)
    SDL_DestroyTexture(vga->texture);
  if (vga->renderer != NULL)
    SDL_DestroyRenderer(vga->renderer);
  if (vga->window != NULL)
    SDL_DestroyWindow(vga->window);
  if (vga->video_initialized)
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
  free(vga->bytes);
#else
  (void)vga;
#endif
}

void vga_update(Vga *vga) {
#if CONFIG_HAS_DEVICE_VGA
  if (vga->sync_pending) {
    if (!present(vga))
      sdl_error("screen update");
    vga->sync_pending = false;
  }
#else
  (void)vga;
#endif
}
