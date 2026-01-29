#include <am.h>
#include <klib.h>
#include <nemu.h>

void message() {
  uint32_t mvendorid[2] = {0}, marchid;
  asm volatile("csrr %0, mvendorid" : "=r"(mvendorid[0]));
  asm volatile("csrr %0, marchid" : "=r"(marchid));
  printf("id: %s_%d\n", mvendorid, marchid);
}
