#include "cpu.h"
#include "device.h"
#include "info.h"
#include "memory.h"

void init_processor(char *log_file, char *img_file) {
  machine_info.pmem = init_pmem(img_file);
  machine_info.cpu = init_cpu(log_file);
  init_device();
}