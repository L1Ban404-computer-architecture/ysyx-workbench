#include "npc.h"
#include <am.h>
#include <klib.h>

extern char _heap_start;
extern char _heap_end;
int main(const char *args);

extern char _ram_start;
#define RAM_SIZE 0x1fff
#define RAM_END ((uintptr_t)&_ram_start + RAM_SIZE)

Area heap = RANGE(&_heap_start, &_heap_end);
static const char mainargs[MAINARGS_MAX_LEN] =
    TOSTRING(MAINARGS_PLACEHOLDER); // defined in CFLAGS

void serial_init() {
  char lcr = inb(SERIAL_PORT + SERIAL_LCR_OFFSET);
  outb(SERIAL_PORT + SERIAL_LCR_OFFSET, 0b11000001);
  outb(SERIAL_PORT + SERIAL_MSB_OFFSET, 0b00000000);
  outb(SERIAL_PORT + SERIAL_LSB_OFFSET, 0b00000001);
  outb(SERIAL_PORT + SERIAL_LCR_OFFSET, lcr);
  outb(SERIAL_PORT + SERIAL_IER_OFFSET, 0b00000010);
}

void putch(char ch) {
  while (inb(SERIAL_PORT + SERIAL_IIR_OFFSET) != 0b11000010)
    ;
  outb(SERIAL_PORT, ch);
}

void message() {
  uint32_t mvendorid[2] = {0}, marchid;
  asm volatile("csrr %0, mvendorid" : "=r"(mvendorid[0]));
  asm volatile("csrr %0, marchid" : "=r"(marchid));
  printf("id: %s_%d\n", mvendorid, marchid);
}

void halt(int code) {
  asm volatile("mv a0, %0; ebreak" : : "r"(code));
  // should not reach here
  while (1)
    ;
}

void bootloader();

void _trm_init() {
  bootloader();
  serial_init();
  message();
  int ret = main(mainargs);
  halt(ret);
}
