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
 *NON-INFinstEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#include <debugger.h>
#include <isa.h>
#include <platform.h>
#include <signal.h>

EngineState engine_state = {.state = ENGINE_STOP};
CPU_state cpu = {};

static void welcome() {
  Log("Sdb: %s", MUXDEF(CONFIG_SDB, ANSI_FMT("ON", ANSI_FG_GREEN),
                        ANSI_FMT("OFF", ANSI_FG_RED)));
  Log("Trace: %s", MUXDEF(CONFIG_TRACE, ANSI_FMT("ON", ANSI_FG_GREEN),
                          ANSI_FMT("OFF", ANSI_FG_RED)));
  Log("Difftest: %s", MUXDEF(CONFIG_DIFFTEST, ANSI_FMT("ON", ANSI_FG_GREEN),
                             ANSI_FMT("OFF", ANSI_FG_RED)));

  Log("Build time: %s, %s", __TIME__, __DATE__);

  printf("Welcome to %s-%s!\n",
         ANSI_FMT(str(__GUEST_ISA__), ANSI_FG_YELLOW ANSI_BG_RED),
         ANSI_FMT(CONFIG_CORE, ANSI_FG_YELLOW ANSI_BG_RED));
  printf("For help, type \"help\"\n");
}

#ifndef CONFIG_TARGET_AM
#include <getopt.h>

static char *log_file = NULL;
static char *diff_so_file = NULL;
static char *img_file = NULL;
static char *elf_file = NULL;
static char *trace_file = NULL;
static char *wave_file = NULL;
static int difftest_port = 1234;

static int parse_args(int argc, char *argv[]) {
  const struct option table[] = {
      {"log", required_argument, NULL, 'l'},
      {"diff", required_argument, NULL, 'd'},
      {"port", required_argument, NULL, 'p'},
      {"help", no_argument, NULL, 'h'},
      {"elf", required_argument, NULL, 'e'},
      {"trace", required_argument, NULL, 't'},
      {"wave", required_argument, NULL, 'w'},
      {0, 0, NULL, 0},
  };
  int o;
  while ((o = getopt_long(argc, argv, "-hl:d:p:e:t:w:", table, NULL)) != -1) {
    switch (o) {
    case 'p':
      sscanf(optarg, "%d", &difftest_port);
      break;
    case 'l':
      log_file = optarg;
      break;
    case 'd':
      diff_so_file = optarg;
      break;
    case 'e':
      elf_file = optarg;
      break;
    case 't':
      trace_file = optarg;
      break;
    case 'w':
      wave_file = optarg;
      break;
    case 1:
      img_file = optarg;
      return 0;
    default:
      printf("Usage: %s [OPTION...] IMAGE [args]\n\n", argv[0]);
      printf("\t-l,--log=FILE           output log to FILE\n");
      printf("\t-d,--diff=REF_SO        run DiffTest with reference REF_SO\n");
      printf("\t-p,--port=PORT          run DiffTest with port PORT\n");
      printf("\t-e,--elf=FILE           ftrace base on FILE\n");
      printf("\n");
      exit(0);
    }
  }
  return 0;
}

void handle_interrupt(int sig) {
  engine_quit();
  Log("Interrupt received, quitting %s ...", CONFIG_CORE);
}

void engine_init(int argc, char *argv[]) {
  parse_args(argc, argv);
  void init_rand(); // timer.c
  init_rand();
  void init_log(const char *log_file); // log.c
  init_log(log_file);
#if defined(CONFIG_ITRACE) || defined(CONFIG_SDB)
  void init_disasm(); // disasm.c
  init_disasm();
#endif

  /* Initialize the processor. */
  void init_cpu(const char *wave_file); // $(platform)/init_exit.c
  init_cpu(wave_file);
  printf("CPU exec once at pc = " FMT_WORD "\n", cpu.pc);
  uint8_t *init_mem(char *img_file); // memory/paddr.c
  uint8_t *pmem = init_mem(img_file);
  void init_device(); // device/device.c
  IFDEF(CONFIG_DEVICE, init_device());

  /* Initialize the debugger. */
  IFDEF(CONFIG_DIFFTEST,
        init_difftest(&cpu, diff_so_file, pmem, difftest_port));
  IFDEF(CONFIG_TRACE, init_trace(elf_file, trace_file));
  IFDEF(CONFIG_SDB, word_t paddr_read(paddr_t addr, int len);
        init_sdb(engine_exec, engine_quit, engine_stop, paddr_read, &cpu));

  /* C-c exit gently */
  signal(SIGINT, handle_interrupt);

  welcome();
}

#else // CONFIG_TARGET_AM
static long load_img() {
  extern char bin_start, bin_end;
  size_t size = &bin_end - &bin_start;
  Log("img size = %ld", size);
  memcpy(guest_to_host(RESET_VECTOR), &bin_start, size);
  return size;
}

void engine_init() {
  init_rand();
  init_mem();
  init_isa();
  load_img();
  IFDEF(CONFIG_DEVICE, init_device());
  welcome();
}
#endif
