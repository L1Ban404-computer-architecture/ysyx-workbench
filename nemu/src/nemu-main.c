/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <common.h>
#include <signal.h>
#include <utils.h>

void handle_interrupt(int sig) {
  nemu_state.state = NEMU_QUIT;
  Log("Interrupt received, quitting NEMU...");
}

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
void engine_close();
int is_exit_status_bad();

int main(int argc, char *argv[]) {
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
  signal(SIGINT, handle_interrupt);
#endif
  engine_start();
  engine_close();

  return is_exit_status_bad();
}
