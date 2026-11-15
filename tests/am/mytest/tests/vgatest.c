#include <klib.h>

#define BAR_COUNT 8

static const uint32_t color_bars[BAR_COUNT] = {
  0x00ffffff, 0x00ffff00, 0x0000ffff, 0x0000ff00,
  0x00ff00ff, 0x00ff0000, 0x000000ff, 0x00000000,
};

static const uint32_t gray_bars[BAR_COUNT] = {
  0x00ffffff, 0x00dbdbdb, 0x00b6b6b6, 0x00929292,
  0x006d6d6d, 0x00494949, 0x00242424, 0x00000000,
};

static void fill_bars(uint32_t *scanline, int width,
                      const uint32_t colors[BAR_COUNT]) {
  for (int bar = 0; bar < BAR_COUNT; bar++) {
    int begin = width * bar / BAR_COUNT;
    int end = width * (bar + 1) / BAR_COUNT;
    for (int x = begin; x < end; x++) {
      scanline[x] = colors[bar];
    }
  }
}

static void draw_rows(uint32_t *scanline, int width,
                      int begin, int end, bool sync_last) {
  for (int y = begin; y < end; y++) {
    io_write(AM_GPU_FBDRAW,
      .x = 0, .y = y, .pixels = scanline, .w = width, .h = 1,
      .sync = sync_last && y == end - 1);
  }
}

int main(void) {
  ioe_init();

  AM_GPU_CONFIG_T gpu = io_read(AM_GPU_CONFIG);
  if (!gpu.present || gpu.width <= 0 || gpu.height <= 0) {
    printf("[vgatest] GPU is unavailable\n");
    return 1;
  }

  uint32_t *scanline = malloc((size_t)gpu.width * sizeof(*scanline));
  if (scanline == NULL) {
    printf("[vgatest] cannot allocate a %d-pixel scanline\n", gpu.width);
    return 1;
  }

  printf("[vgatest] drawing %d x %d color bars\n", gpu.width, gpu.height);

  int split = gpu.height - gpu.height / 4;
  fill_bars(scanline, gpu.width, color_bars);
  draw_rows(scanline, gpu.width, 0, split, false);

  fill_bars(scanline, gpu.width, gray_bars);
  draw_rows(scanline, gpu.width, split, gpu.height, true);

  printf("[vgatest] display ready\n");
  while (1) {
  }
}
