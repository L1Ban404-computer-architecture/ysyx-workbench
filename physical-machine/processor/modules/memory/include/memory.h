#include "common.h"

uint8_t *init_pmem(char *img_file);
void inst_fetch();
void access_memory();
static inline bool in_pmem(paddr_t addr) {
  return addr - CONFIG_MBASE < CONFIG_MSIZE;
}
