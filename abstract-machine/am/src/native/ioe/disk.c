#include <am.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#define BLKSZ 512

static int disk_size = 0;
static FILE *fp = NULL;

void __am_disk_init() {
  // diskimg 未设置或打开失败时，设备保持 absent，不创建隐式镜像文件。
  const char *diskimg = getenv("diskimg");
  if (diskimg) {
    fp = fopen(diskimg, "r+");
    if (fp) {
      fseek(fp, 0, SEEK_END);
      disk_size = (ftell(fp) + 511) / 512;
      rewind(fp);
    }
  }
}

void __am_disk_config(AM_DISK_CONFIG_T *cfg) {
  cfg->present = (fp != NULL);
  cfg->blksz = BLKSZ;
  cfg->blkcnt = disk_size;
}

void __am_disk_status(AM_DISK_STATUS_T *stat) {
  stat->ready = (fp != NULL);
}

void __am_disk_blkio(AM_DISK_BLKIO_T *io) {
  // 空请求是合法空操作；非空请求必须完整落在镜像范围内。
  if (!fp || io->blkcnt == 0) return;
  assert(io->blkno >= 0 && io->blkcnt > 0);
  assert(io->blkno <= disk_size && io->blkcnt <= disk_size - io->blkno);
  assert(fseek(fp, (long)io->blkno * BLKSZ, SEEK_SET) == 0);
  size_t ret;
  if (io->write) {
    ret = fwrite(io->buf, BLKSZ, io->blkcnt, fp);
    fflush(fp);
  } else {
    ret = fread(io->buf, BLKSZ, io->blkcnt, fp);
  }
  assert(ret == (size_t)io->blkcnt);
}
