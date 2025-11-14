#include "common.h"
#include "debugger.h"
#include "engine.h"
#include "log.h"
#include "processor.h"
#include <getopt.h>

MachineInfo machine_info;
MachineState machine_state = {.state = MACHINE_STOP};

static char *log_file = NULL;
static char *diff_so_file = NULL;
static char *img_file = NULL;
static char *elf_file = NULL;
static int difftest_port = 1234;

void init_rand();

static int parse_args(int argc, char *argv[]) {
  const struct option table[] = {
      {"log", required_argument, NULL, 'l'},
      {"diff", required_argument, NULL, 'd'},
      {"port", required_argument, NULL, 'p'},
      {"help", no_argument, NULL, 'h'},
      {"elf", required_argument, NULL, 'e'},
      {0, 0, NULL, 0},
  };
  int o;
  while ((o = getopt_long(argc, argv, "-hl:d:p:e:", table, NULL)) != -1) {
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

static void welcome() {
  Log("Trace: %s", MUXDEF(CONFIG_TRACE, ANSI_FMT("ON", ANSI_FG_GREEN),
                          ANSI_FMT("OFF", ANSI_FG_RED)));
  IFDEF(CONFIG_TRACE,
        Log("If trace is enabled, a log file will be generated "
            "to record the trace. This may lead to a large log file. "
            "If it is not necessary, you can disable it in menuconfig"));
  Log("Build time: %s, %s", __TIME__, __DATE__);
  printf("Welcome to %s-%s!\n",
         ANSI_FMT(str(__GUEST_ISA__), ANSI_FG_YELLOW ANSI_BG_RED),
         ANSI_FMT(MUXDEF(CONFIG_CORE_NPC, "NPC", "NEMU"),
                  ANSI_FG_YELLOW ANSI_BG_RED));
  printf("For help, type \"help\"\n");
}

void engine_init(int argc, char *argv[]) {
  machine_info.state = &machine_state;
  // base initialization
  parse_args(argc, argv);
  init_rand();
  init_log(log_file);
  // processor initialization
  init_processor(img_file, &machine_info);
  // debugger initialization
  IFDEF(CONFIG_SDB, init_sdb(log_file, &machine_info));
  IFDEF(CONFIG_TRACE, init_trace(log_file, elf_file, &machine_info));
  IFDEF(CONFIG_DIFFTEST,
        init_difftest(diff_so_file, difftest_port, &machine_info));
  // Display welcome message.
  welcome();
}