#ifndef __PLATFORM_H__
#define __PLATFORM_H__

#include <common.h>

enum { NEMU_RUNNING, NEMU_STOP, NEMU_END, NEMU_ABORT, NEMU_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} NEMUState;

extern NEMUState nemu_state;

void engine_init(int argc, char *argv[]);
void engine_start();
void engine_exec(uint64_t n);
void engine_close();

static inline bool is_running() { return nemu_state.state == NEMU_RUNNING; }
static inline bool engine_ret_good() {
  return (nemu_state.state == NEMU_END && nemu_state.halt_ret == 0) ||
         (nemu_state.state == NEMU_QUIT);
}
static inline void engine_run() { nemu_state.state = NEMU_RUNNING; }
static inline void engine_stop() { nemu_state.state = NEMU_STOP; }
static inline void engine_quit() { nemu_state.state = NEMU_QUIT; }

static inline void set_engine_state(int state, vaddr_t pc, int halt_ret) {
  nemu_state.state = state;
  nemu_state.halt_pc = pc;
  nemu_state.halt_ret = halt_ret;
}

#endif