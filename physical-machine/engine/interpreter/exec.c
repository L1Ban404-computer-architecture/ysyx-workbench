/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#include <common.h>
#include <debugger.h>
#include <locale.h>
#include <platform.h>

uint64_t g_timer = 0;
uint64_t g_nr_guest_inst = 0;

void statistic() {
  IFNDEF(CONFIG_TARGET_AM, setlocale(LC_NUMERIC, ""));
#define NUMBERIC_FMT MUXDEF(CONFIG_TARGET_AM, "%", "%'") PRIu64
  Log("host time spent = " NUMBERIC_FMT " us", g_timer);
  Log("total guest instructions = " NUMBERIC_FMT, g_nr_guest_inst);
  if (g_timer > 0)
    Log("simulation frequency = " NUMBERIC_FMT " inst/s",
        g_nr_guest_inst * 1000000 / g_timer);
  else
    Log("Finish running in less than 1 us and can not calculate the simulation "
        "frequency");
}

void disasm(Decode *s) {
#if defined(CONFIG_ITRACE) || defined(CONFIG_SDB)
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst;
#ifdef CONFIG_ISA_x86
  for (i = 0; i < ilen; i++) {
#else
  for (i = ilen - 1; i >= 0; i--) {
#endif
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0)
    space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);
  p += space_len;
  printf("Executing instruction at PC = " FMT_WORD ": %08x\n", s->pc,
         s->isa.inst);
  exit(0);
  void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
              MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc), (uint8_t *)&s->isa.inst,
              ilen);
#endif
}

static void engine_exec_once() {
  Decode s;
  g_nr_guest_inst++;

  void cpu_exec_once(Decode *);
  cpu_exec_once(&s);

  if (engine_state.state != ENGINE_RUNNING) {
    return;
  }

#if defined(CONFIG_ITRACE) || defined(CONFIG_SDB)
  disasm(&s);
#endif

#ifdef CONFIG_ITRACE_COND
  if ((g_nr_guest_inst >= CONFIG_TRACE_START) &&
      (g_nr_guest_inst <= CONFIG_TRACE_END)) {
    IFDEF(ITRACE_COND, log_write("%s\n", s.logbuf););
  }
#endif
  extern DebugInfo debug_info;
  IFDEF(CONFIG_SDB, sdb_step(&debug_info));
  IFDEF(CONFIG_TRACE, trace_step(&debug_info));
  IFDEF(CONFIG_DIFFTEST, bool diff = difftest_step(&debug_info));
  IFDEF(CONFIG_DEVICE, void device_step(); device_step(););
#ifdef CONFIG_DIFFTEST
  if (diff) {
    printf(ANSI_FMT("%s\n", ANSI_FG_RED), s.logbuf);
    set_engine_state(ENGINE_ABORT, s.pc, 1);
  }
#endif
}

void engine_exec(uint64_t n) {
  if (engine_state.state == ENGINE_STOP)
    engine_state.state = ENGINE_RUNNING;
  else {
    printf("%s has finished running, please restart\n", CONFIG_CORE);
    return;
  }
  uint64_t timer_start = get_time();
  for (; n > 0; n--) {
    engine_exec_once();
    if (engine_state.state != ENGINE_RUNNING)
      break;
  }
  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;

  switch (engine_state.state) {
  case ENGINE_RUNNING:
    engine_state.state = ENGINE_STOP;
    break;
  case ENGINE_END:
  case ENGINE_ABORT:
    Log("%s: %s at pc = " FMT_WORD, CONFIG_CORE,
        (engine_state.state == ENGINE_ABORT
             ? ANSI_FMT("ABORT", ANSI_FG_RED)
             : (engine_state.halt_ret == 0
                    ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN)
                    : ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
        engine_state.halt_pc);
    // fall through
  case ENGINE_QUIT:
    statistic();
  }
}

void engine_start() {
#if defined(CONFIG_SDB)
  void sdb_mainloop();
  sdb_mainloop();
#else
  engine_exec(-1);
#endif
}
