#include "Vtop.h"
#include <nvboard.h>
extern Vtop *top;
void nvboard_bind_all_pins(Vtop *top);
extern "C" {
void init_device() {
  nvboard_bind_all_pins(top);
  nvboard_init();
}
void close_device() { nvboard_quit(); }
void device_step() { nvboard_update(); }
}