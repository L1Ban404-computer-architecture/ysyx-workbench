#ifndef __PLATFORM_H__
#define __PLATFORM_H__

#include <common.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { ENGINE_RUNNING, ENGINE_STOP, ENGINE_END, ENGINE_ABORT, ENGINE_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} EngineState;

extern EngineState engine_state;

void engine_init(int argc, char *argv[]);
void engine_start();
void engine_exec(uint64_t n);
void engine_close();

static inline bool is_running() { return engine_state.state == ENGINE_RUNNING; }
static inline bool engine_ret_good() {
  return (engine_state.state == ENGINE_END && engine_state.halt_ret == 0) ||
         (engine_state.state == ENGINE_QUIT);
}
static inline void engine_run() { engine_state.state = ENGINE_RUNNING; }
static inline void engine_stop() { engine_state.state = ENGINE_STOP; }
static inline void engine_quit() { engine_state.state = ENGINE_QUIT; }

static inline void set_engine_state(int state, vaddr_t pc, int halt_ret) {
  engine_state.state = state;
  engine_state.halt_pc = pc;
  engine_state.halt_ret = halt_ret;
}

#ifdef __cplusplus
}
#endif

#endif