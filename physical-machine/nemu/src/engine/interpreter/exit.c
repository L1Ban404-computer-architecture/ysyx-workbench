#include <common.h>
#include <cpu/ifetch.h>
#include <isa.h>
#include <platform.h>

void close_cpu();
void close_trace();
void close_device();

void engine_close() {
  close_cpu();
  IFDEF(CONFIG_TRACE, close_trace());
  IFDEF(CONFIG_DEVICE, close_device());
}
