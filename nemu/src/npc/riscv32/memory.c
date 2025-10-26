#include <memory/paddr.h>

int mem_read(int raddr) { return paddr_read(raddr, 4); }

void mem_write(int waddr, int wdata, char bytenum) {
  paddr_write(waddr, wdata, bytenum);
}