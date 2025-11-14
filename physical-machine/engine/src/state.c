#include "engine.h"

MachineState machine_state = {.state = MACHINE_STOP};

int is_exit_status_bad() {
  int good =
      (machine_state.state == MACHINE_END && machine_state.halt_ret == 0) ||
      (machine_state.state == MACHINE_QUIT);
  return !good;
}
