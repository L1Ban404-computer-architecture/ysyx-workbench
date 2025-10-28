#include "Vtop.h"
#include "dev.h"
#include "main.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern Vtop *top;
extern VerilatedFstC *tfp;

// 64KB memory
#define ADDR_MAX 0x1000000
#define ADDR_OFFSET 0x80000000
static uint8_t memory[ADDR_MAX];

#ifdef USE_HEX
void init_memory(const char *file) {
  // Load the hex file into memory
  FILE *fp = fopen(file, "r");
  assert(fp != NULL);
  // 跳过.hex文件的第一行
  char line[256];
  fgets(line, sizeof(line), fp);
  // 逐行读取
  uint32_t addr = 0;
  while (fgets(line, sizeof(line), fp) != NULL) {
    assert(addr < ADDR_MAX && "Hex file is too large to fit in memory");
    // 舍弃前7个字符
    char *ptr = line + 7;
    // 读取8个32位16进制数，hex文件中不同数字之间用空格分隔
    for (int i = 0; i < 8; i++) {
      uint32_t value;
      if (sscanf(ptr, "%x", &value) != 1) {
        break; // 读取失败，跳出循环
      }
      *(uint32_t *)(memory + addr) = value;
      addr += 4;
      // 移动指针到下一个数字
      while (*ptr != ' ' && *ptr != '\0' && *ptr != '\n') {
        ptr++;
      }
      while (*ptr == ' ') {
        ptr++;
      }
    }
  }
  fclose(fp);
}
#elif defined(USE_BIN)
void init_memory(const char *file) {
  // Load the binary file into memory
  FILE *fp = fopen(file, "rb");
  assert(fp != NULL);
  fseek(fp, 0, SEEK_END);
  size_t file_size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  assert(file_size <= ADDR_MAX);
  size_t ret = fread(memory, 1, file_size, fp);
  assert(ret == file_size);
  if (ret < ADDR_MAX) {
    memset(memory + ret, 0, ADDR_MAX - ret);
  }
  fclose(fp);
}
#else
#include <iostream>
void init_memory(const char *file) {
  // Generate the binary file using the script
  pid_t pid = fork();
  if (pid == 0) {
    execl("/bin/bash", "bash", "./testbench/image/image_gen.sh", file,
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

  // remove img.*
  std::remove("./build/img.bin");
  std::remove("./build/img.o");
  std::remove("./build/img.elf");
}
#endif

void dump_memory(const char *file) {
  FILE *fp = std::fopen(file, "w");
  assert(fp != NULL);
  for (uint32_t addr = 0; addr < ADDR_MAX; addr += 4) {
    uint32_t value = *(uint32_t *)(memory + addr);
    if (value != 0)
      std::fprintf(fp, "%08X: %08X\n", addr + ADDR_OFFSET, value);
  }
  std::fclose(fp);
}

extern "C" int mem_read(int raddr) {
  if (raddr == 0x20000000 || raddr == 0x20000004) { // 读取当前时间
    uint64_t us = get_time();
    if (raddr == 0x20000000)
      return (uint32_t)us;
    else
      return (uint32_t)(us >> 32);
  }
  raddr = raddr - ADDR_OFFSET;
  if (raddr >= 0 && raddr < ADDR_MAX)
    return *(uint32_t *)(memory + (raddr & ~0x3));
  return 0;
}
extern "C" int inst_read(int raddr) { return mem_read(raddr); }
extern "C" void mem_write(int waddr, int wdata, char wmask) {
  if (waddr == 0x10000000) { // 串口输出
    // 输出字符到控制台
    putchar(wdata & 0xFF);
    fflush(stdout);
    return;
  }
  waddr = waddr - ADDR_OFFSET;
  if (waddr < 0 || waddr >= ADDR_MAX) {
    printf(ANSI_FMT("HIT BAD TRAP: ", ANSI_FG_RED));
    printf("The addr %d overload\n", waddr);
    tfp->close();
    dump_memory("./build/image_new.txt");
    exit(-1);
  }
  waddr = waddr & ~0x3; // 4字节对齐
  for (int i = 0; i < 4; i++) {
    if (wmask & (1 << i)) {
      *(uint8_t *)(memory + waddr + i) = (wdata >> (i * 8)) & 0xFF;
    }
  }
}