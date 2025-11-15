#include "common.h"
#include "debugger.h"
#include "log.h"
#include "processor.h"

extern MachineState machine_state;

uint64_t g_nr_guest_inst = 0;
uint64_t g_timer = 0;
uint64_t get_time();

static void engine_exec_once() {
  processor_exec_once();
  g_nr_guest_inst++;
  IFDEF(CONFIG_SDB_WP, sdb_wp_check());
  IFDEF(CONFIG_TRACE, trace_step());
  IFDEF(CONFIG_DIFFTEST, difftest_step());
}

static void engine_exec(uint64_t n) {
  switch (machine_state.state) {
  case MACHINE_END:
  case MACHINE_ABORT:
  case MACHINE_QUIT:
    printf("Program execution has ended. To restart the program, exit MACHINE "
           "and run again.\n");
    return;
  default:
    machine_state.state = MACHINE_RUNNING;
  }

  uint64_t timer_start = get_time();
  for (; n > 0; n--) {
    engine_exec_once();
    if (machine_state.state != MACHINE_RUNNING)
      break;
  }
  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;
}

void engine_run() {
#ifdef CONFIG_SDB
  sdb_mainloop();
#else
  engine_exec(-1);
#endif
}
