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
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <utils.h>

uint64_t g_timer = 0;
uint64_t g_nr_guest_inst = 0;

void cpu_exec_once(Decode *);
void sdb_check_bp(Decode *);
void trace_step(Decode *);
void device_step();

static void engine_exec_once(Decode *s) {
  g_nr_guest_inst++;
  s->pc = cpu.pc;
  cpu_exec_once(s);
  cpu.pc = s->dnpc;
  // #ifdef CONFIG_ITRACE_COND
  //   if (ITRACE_COND) {
  //     log_write("%s\n", s->logbuf);
  //     IFDEF(CONFIG_ITRACE, ring_log_write(INST_LOG, "%s\n", s->logbuf);)
  //   }
  // #endif
  //   IFDEF(CONFIG_SDB_WP, sdb_check_bp(s));
  //   IFDEF(CONFIG_TRACE, trace_step(s));
  //   IFDEF(CONFIG_DIFFTEST, difftest_step(s->pc, s->dnpc));
  //   IFDEF(CONFIG_DEVICE, device_step());
}

void engine_exec(uint64_t n) {
  Decode s;
  nemu_state.state = NEMU_RUNNING;
  uint64_t timer_start = get_time();
  for (; n > 0; n--) {
    engine_exec_once(&s);
    if (nemu_state.state != NEMU_RUNNING)
      break;
  }
  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;
}

void sdb_mainloop();
void engine_start() {
#if defined(CONFIG_SDB)
  sdb_mainloop();
#else
  engine_exec(-1);
#endif
}
