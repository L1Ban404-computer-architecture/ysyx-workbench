#include "cpu.h"
#include "device.h"
#include "info.h"
#include "memory.h"
void processor_exec_once() {
  inst_fetch();
  decode_and_execute();
  if (likely(in_pmem(machine_info.mem_addr)))
    access_memory();
  else
    access_device();
  IFDEF(CONFIG_DEVICE, device_update());
}