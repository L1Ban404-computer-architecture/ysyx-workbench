#ifndef __PLATFORM_H__
#define __PLATFORM_H__

#include <common.h>

enum { NPC_RUNNING, NPC_STOP, NPC_END, NPC_ABORT, NPC_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} NPCState;

extern NPCState npc_state;

void engine_init(int argc, char *argv[]);
void engine_start();
void engine_exec(uint64_t n);
void engine_close();

static inline bool is_running() { return npc_state.state == NPC_RUNNING; }
static inline bool engine_ret_good() {
  return (npc_state.state == NPC_END && npc_state.halt_ret == 0) ||
         (npc_state.state == NPC_QUIT);
}
static inline void engine_run() { npc_state.state = NPC_RUNNING; }
static inline void engine_stop() { npc_state.state = NPC_STOP; }
static inline void engine_quit() { npc_state.state = NPC_QUIT; }

static inline void set_engine_state(int state, vaddr_t pc, int halt_ret) {
  npc_state.state = state;
  npc_state.halt_pc = pc;
  npc_state.halt_ret = halt_ret;
}

#endif