#include <common.h>

void close_cpu();
void close_trace();
void close_device();

void engine_close() {
  assert(0);
  close_cpu();
  IFDEF(CONFIG_TRACE, close_trace());
  IFDEF(CONFIG_DEVICE, close_device());
}
