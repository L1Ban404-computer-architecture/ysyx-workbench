#include <common.h>

void close_cpu();
void close_trace();
void close_device();

void engine_close() {
  close_cpu();
  IFDEF(CONFIG_TRACE, close_trace());
  assert(0);
  IFDEF(CONFIG_DEVICE, close_device());
}
