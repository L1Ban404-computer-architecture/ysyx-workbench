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
#include <stdio.h>
#include <stdlib.h>
#include <utils.h>

static volatile sig_atomic_t sigint_received = 0;

void handle_interrupt(int sig) {
  sigint_received++;
  printf("\n[NEMU] Received SIGINT (count: %d), setting state to QUIT...\n",
         sigint_received);
  fflush(stdout);

  if (sigint_received >= 2) {
    printf("[NEMU] Received SIGINT twice, forcing exit!\n");
    fflush(stdout);
    exit(1);
  }

  nemu_state.state = NEMU_QUIT;
}

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
  signal(SIGINT, handle_interrupt);
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
