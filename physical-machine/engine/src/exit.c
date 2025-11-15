#include "common.h"
#include "debugger.h"
#include "log.h"
#include "processor.h"

extern MachineState machine_state;
extern uint64_t g_nr_guest_inst;
extern uint64_t g_timer;

void engine_exit() {
  switch (machine_state.state) {
  case MACHINE_RUNNING:
    machine_state.state = MACHINE_STOP;
    break;
  case MACHINE_END:
  case MACHINE_ABORT:
    Log("machine: %s at pc = " FMT_WORD,
        (machine_state.state == MACHINE_ABORT
             ? ANSI_FMT("ABORT", ANSI_FG_RED)
             : (machine_state.halt_ret == 0
                    ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN)
                    : ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
        machine_state.halt_pc);
  case MACHINE_QUIT:
    Log("host time spent = %'lu us", g_timer);
    Log("total guest instructions = %'lu", g_nr_guest_inst);
    if (g_timer > 0)
      Log("simulation frequency = %'lu inst/s",
          g_nr_guest_inst * 1000000 / g_timer);
    else
      Log("Finish running in less than 1 us and can not calculate the "
          "simulation "
          "frequency");
  }

  close_processor();
  IFDEF(CONFIG_TRACE, close_trace());
}

void assert_fail_msg() {
  isa_reg_display();
  engine_exit();
}