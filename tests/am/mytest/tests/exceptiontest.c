#include "trap.h"

#include <stdint.h>

#define INVALID_INSTRUCTION_ADDRESS ((uintptr_t)0x10000000u)
#define INVALID_DATA_ADDRESS        ((uintptr_t)0x11000000u)

typedef void (*Trigger)(void);

static volatile uintptr_t trap_cause;
static volatile uintptr_t trap_epc;
static volatile uintptr_t trap_tval;

/* 异常返回后清除处理器，再回到触发函数的调用者。 */
static void resume_after_trap(void) {
  cte_init(NULL);
}

static Context *capture_trap(Event ev, Context *ctx) {
  (void)ev;
  trap_cause = ctx->mcause;
  trap_epc = ctx->mepc;
  trap_tval = ctx->mtval;
  ctx->mepc = (uintptr_t)resume_after_trap;
  return ctx;
}

__attribute__((noinline))
static void jump_to(uintptr_t target) {
  asm volatile("jalr x0, 0(%0)" : : "r"(target) : "memory");
}

static void trigger_pc_misaligned(void) {
  jump_to((uintptr_t)jump_to + 2u);
}

static void trigger_instruction_access(void) {
  /* UART 区域不可执行，因此这里仍属于指令访问错误。 */
  jump_to(INVALID_INSTRUCTION_ADDRESS);
}

static void trigger_illegal(void) {
  asm volatile(".word 0xffffffff" ::: "memory");
}

static uint32_t aligned_data __attribute__((aligned(4)));

static void trigger_load_misaligned(void) {
  uintptr_t address = (uintptr_t)&aligned_data + 1u;
  asm volatile("lw t0, 0(%0)" : : "r"(address) : "t0", "memory");
}

static void trigger_load_access(void) {
  uintptr_t address = INVALID_DATA_ADDRESS;
  asm volatile("lw t0, 0(%0)" : : "r"(address) : "t0", "memory");
}

static void trigger_store_misaligned(void) {
  uintptr_t address = (uintptr_t)&aligned_data + 1u;
  asm volatile("sw zero, 0(%0)" : : "r"(address) : "memory");
}

static void trigger_store_access(void) {
  uintptr_t address = INVALID_DATA_ADDRESS;
  asm volatile("sw zero, 0(%0)" : : "r"(address) : "memory");
}

typedef struct {
  const char *name;
  uintptr_t cause;
  Trigger trigger;
} ExceptionTest;

static const ExceptionTest tests[] = {
  {"pc-misaligned", 0, trigger_pc_misaligned},
  {"instruction-access", 1, trigger_instruction_access},
  {"illegal", 2, trigger_illegal},
  {"load-misaligned", 4, trigger_load_misaligned},
  {"load-access", 5, trigger_load_access},
  {"store-misaligned", 6, trigger_store_misaligned},
  {"store-access", 7, trigger_store_access},
};

static const ExceptionTest *find_test(const char *name) {
  for (unsigned int i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
    if (strcmp(name, tests[i].name) == 0) return &tests[i];
  }
  return NULL;
}

static void print_usage(void) {
  printf("usage: mainargs=<test>\n");
  printf("tests: pc-misaligned instruction-access illegal ");
  printf("load-misaligned load-access store-misaligned store-access\n");
}

static int run_test(const ExceptionTest *test) {
  trap_cause = (uintptr_t)-1;
  trap_epc = 0;
  trap_tval = 0;

  // cte_init(capture_trap);
  test->trigger();
  // cte_init(NULL);

  printf("[exceptiontest] %s: mcause=%u mepc=0x%08x mtval=0x%08x\n",
         test->name, (unsigned)trap_cause, (unsigned)trap_epc,
         (unsigned)trap_tval);
  return trap_cause == test->cause ? 0 : 1;
}

int main(const char *args) {
  const ExceptionTest *test = args == NULL ? NULL : find_test(args);
  if (test == NULL) {
    print_usage();
    return 1;
  }
  return run_test(test);
}
