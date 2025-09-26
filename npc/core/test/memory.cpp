#include "Vtop.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>

extern Vtop *top;
// 64KB memory
#define ADDR_MAX 0x10000
static uint8_t memory[ADDR_MAX];

void init_memory(const char *file) {
  // Generate the binary file using the script
  pid_t pid = fork();
  if (pid == 0) {
    execl("/bin/bash", "bash", "./core/test/image_gen.sh", file,
          (char *)nullptr);
    _exit(127);
  } else if (pid > 0) {
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
      std::cout << "Script exited with code: " << WEXITSTATUS(status)
                << std::endl;
    }
  } else
    assert(!"fork() failed");

  // Load the binary file into memory
  FILE *fp = fopen("./build/img.bin", "rb");
  assert(fp != NULL);
  fseek(fp, 0, SEEK_END);
  size_t file_size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  assert(file_size <= 0x10000);
  size_t ret = fread(memory, 1, file_size, fp);
  assert(ret == file_size);
  if (ret < 0x10000) {
    memset(memory + ret, 0, 0x10000 - ret);
  }
  fclose(fp);
}

void read_memory() {
  // Read instruction
  assert(top->io_addr_inst_cpp < 0x10000);
  top->io_inst_cpp = *(uint32_t *)(memory + top->io_addr_inst_cpp);
  // Read data
  if (top->io_addr_cpp < 0x10000) {
    switch (top->io_byte_sel_cpp) {
    case 0:
      top->io_rdata_cpp = *(uint8_t *)(memory + top->io_addr_cpp);
      break;
    case 1:
      top->io_rdata_cpp = *(uint16_t *)(memory + top->io_addr_cpp);
      break;
    default:
      top->io_rdata_cpp = *(uint32_t *)(memory + top->io_addr_cpp);
    }
  }
}
void write_memory() {
  // Write data
  if (top->io_wen_cpp == 0)
    return;
  assert(top->io_addr_cpp < 0x10000);
  switch (top->io_byte_sel_cpp) {
  case 0:
    *(uint8_t *)(memory + top->io_addr_cpp) = top->io_wdata_cpp;
    break;
  case 1:
    *(uint16_t *)(memory + top->io_addr_cpp) = top->io_wdata_cpp;
    break;
  default:
    *(uint32_t *)(memory + top->io_addr_cpp) = top->io_wdata_cpp;
  }
}

void dump_memory(const char *file) {
  FILE *fp = std::fopen(file, "w");
  assert(fp != NULL);
  for (uint32_t addr = 0; addr < ADDR_MAX; addr += 4) {
    uint32_t value = *(uint32_t *)(memory + addr);
    if (value != 0)
      std::fprintf(fp, "%08X: %08X\n", addr, value);
  }
  std::fclose(fp);
}

extern "C" int mem_read(int raddr) {
  raddr = raddr & ~0x3u;
  return *(uint32_t *)(memory + raddr);
}
extern "C" void mem_write(int waddr, int wdata, char wmask) {
  waddr = waddr & ~0x3u;
  for (int i = 0; i < 4; i++) {
    if ((wmask >> i) & 0x1) {
      *(uint8_t *)(memory + waddr + i) = (wdata >> (i * 8)) & 0xff;
    }
  }
}