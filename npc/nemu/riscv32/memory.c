#include <memory/paddr.h>

extern "C" int mem_read(int raddr) { return paddr_read(raddr, 4); }

extern "C" void mem_write(int waddr, int wdata, char bytenum) {
  paddr_write(waddr, wdata, bytenum);
}