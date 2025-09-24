#include "Vtop.h"
#include <cassert>

extern Vtop *top;
// 64KB memory
static uint8_t memory[0x10000];

void init_memory(const char *file) {
  FILE *fp = fopen(file, "rb");
  assert(fp != NULL);

  // Get file size
  fseek(fp, 0, SEEK_END);
  size_t file_size = ftell(fp);
  fseek(fp, 0, SEEK_SET);

  // Make sure the file does not exceed the memory size
  assert(file_size <= 0x10000);

  size_t ret = fread(memory, 1, file_size, fp);
  assert(ret == file_size); // Ensure complete reading

  // Clear remaining memory
  if (ret < 0x10000) {
    memset(memory + ret, 0, 0x10000 - ret);
  }

  fclose(fp);
}

void update_memory() {
  // Read instruction
  assert(top->io_addr_inst_cpp < 0x10000);
  top->io_inst_cpp = *(uint32_t *)(memory + top->io_addr_inst_cpp);
  // Read data
  assert(top->io_addr_cpp < 0x10000);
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
  // Write data
  if (!top->io_wen_cpp)
    return;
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
  FILE *fp = fopen(file, "wb");
  assert(fp != NULL);
  size_t ret = fwrite(memory, 1, sizeof(memory), fp);
  assert(ret == sizeof(memory));
  fclose(fp);
}