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

#include <debugger.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdbool.h>

#define MAX_INST_TO_PRINT 10

static void (*engine_exec)(uint64_t) = NULL;
static void (*engine_quit)(void) = NULL;
static void (*engine_stop)(void) = NULL;
static word_t (*paddr_read)(paddr_t, int);

void init_regex();
void init_wp_pool();
void watchpoint_display();
uint32_t expr(char *e, bool *success);
bool new_wp(char *expr);
bool free_wp(int NO);

CPU_state *cpu_sdb;
bool show_flag = true;

/* We use the `readline' library to provide more flexibility to read from
 * stdin. */
static char *rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_help(char *args);
static int cmd_c(char *args);
static int cmd_q(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);
static int cmd_test(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler)(char *);
} cmd_table[] = {
    {"help", "Display information about all supported commands", cmd_help},
    {"c", "Continue the execution of the program", cmd_c},
    {"q", "Exit NEMU", cmd_q},
    {"si", "Single-step implementation", cmd_si},
    {"info", "Print Program Status", cmd_info},
    {"x", "Scan memory", cmd_x},
    {"p", "Expression evaluation", cmd_p},
    {"w", "Set up a watchpoint", cmd_w},
    {"d", "Delete a watchpoint", cmd_d},
    {"test", "For testing", cmd_test},
    /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

void sdb_mainloop() {

  for (char *str; (str = rl_gets()) != NULL;) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) {
      continue;
    }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) {
          return;
        }
        break;
      }
    }

    if (i == NR_CMD) {
      printf("Unknown command '%s'\n", cmd);
    }
  }
}

void init_sdb(void (*engine_exec_ptr)(uint64_t), void (*engine_quit_ptr)(void),
              void (*engine_stop_ptr)(void),
              word_t (*paddr_read_ptr)(paddr_t, int), CPU_state *cpu_ptr) {
  cpu_sdb = cpu_ptr;
  /* Compile the regular expressions. */
  init_regex();
  /* Initialize the watchpoint pool. */
  init_wp_pool();
  /* Initialize the engine interface */
  engine_exec = engine_exec_ptr;
  engine_quit = engine_quit_ptr;
  engine_stop = engine_stop_ptr;
  paddr_read = paddr_read_ptr;
}

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  } else {
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_c(char *args) {
  show_flag = false;
  engine_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  engine_quit();
  return -1;
}

static int cmd_si(char *args) {
  char *endptr;
  uint32_t val = 1;
  char *arg = strtok(NULL, " ");

  if (arg) {
    val = strtoul(arg, &endptr, 0);
    if (*endptr != '\0') {
      printf("Please enter a positive integer.\n");
      return 0;
    }
  }
  if (val < MAX_INST_TO_PRINT)
    show_flag = true;
  else
    show_flag = false;
  engine_exec(val);
  return 0;
}

static int cmd_info(char *args) {
  char *arg = strtok(NULL, " ");
  switch (*arg) {
  case 'r':
    isa_reg_display(cpu_sdb);
    return 0;
  case 'w':
    watchpoint_display();
    break;
  default:
    break;
  }
  return 0;
}

static int cmd_x(char *args) {
  char *arg1 = strtok(NULL, " ");
  char *arg2 = strtok(NULL, " ");
  char *endptr1;
  char *endptr2;
  uint32_t val1 = strtoul(arg1, &endptr1, 0);
  uint32_t val2 = strtoul(arg2, &endptr2, 0);

  if (*endptr1 != '\0') {
    printf("Please enter a positive integer as arg1.\n");
    return 0;
  }
  if (*endptr2 != '\0' || val2 < PMEM_LEFT || val2 > PMEM_RIGHT) {
    printf("Invalid address.\n");
    return 0;
  }
  uint32_t *haddr;
  for (int i = 0; i < val1; i++) {
    printf("0X%08X: 0X%08X\n", val2, paddr_read(val2, 4));
    val2 = val2 + 4;
  }
  return 0;
}

static int cmd_p(char *args) {
  bool success;
  uint32_t result = expr(args, &success);
  if (success)
    printf("The expression is calculated as: %u\n", result);
  return 0;
}

static int cmd_w(char *args) {
  new_wp(args);
  return 0;
}

static int cmd_d(char *args) {
  char *endptr;
  uint32_t val = strtoul(args, &endptr, 0);
  if (*endptr != '\0') {
    printf("Please enter a positive integer as arg1.\n");
    return 0;
  }
  free_wp(val);
  return 0;
}

static int cmd_test(char *args) {
  int i = 0;
  int j = 0;
  FILE *f_input;
  char buf[65536];
  bool success;

  f_input = fopen("./tools/gen-expr/build/input", "r");
  if (f_input == NULL) {
    printf("Unable to open the file.\n");
    return -1;
  }

  while (fgets(buf, sizeof(buf), f_input) != NULL) {
    // delete newlines
    const uint32_t len = strlen(buf);
    buf[len - 1] = '\0';
    i++;
    char *args1 = strtok(buf, " ");
    char *endptr1;
    uint32_t result1 = strtoul(args1, &endptr1, 0);
    Assert(*endptr1 == '\0', "Pass the pre-calculated result non-number:%s",
           args1);
    char *args2 = strtok(NULL, " ");
    const uint32_t result2 = expr(args2, &success);
    if (!success)
      printf("======\nComputing expressions calculation failed:%d : %s\n", i,
             args2);
    else if (result1 == result2)
      j++;
    else {
      printf("======\nComputing expressions:%d: %s\n", i, args2);
      printf("The pre-calculated result is: %u\n", result1);
      printf("The expression is evaluated as: %u\n", result2);
    }
  }
  printf("The number of inspections is %d, the number of passes is %d\n", i, j);
  return 0;
}

void sdb_step(DebugInfo *info) {
  if (show_flag)
    puts(info->s->logbuf);

#ifdef CONFIG_SDB_WP
  bool sdb_check_bp(DebugInfo *);
  if (sdb_check_bp(info))
    engine_stop();
#endif
}
