#include <am.h>
#include <klib.h>

#define MSTATUS_MPP_M ((uintptr_t)3 << 11)
#define MCAUSE_INTERRUPT_BIT \
  ((uintptr_t)1 << (sizeof(uintptr_t) * 8 - 1))

// runner 当前为单核平台，因此只需维护一个全局事件处理器。
static Context* (*user_handler)(Event, Context*) = NULL;

static void print_trap_context(const Context *c) {
  printf("Trap CSR: mcause=0x%08x mepc=0x%08x mtval=0x%08x mstatus=0x%08x\n",
         (unsigned)c->mcause, (unsigned)c->mepc,
         (unsigned)c->mtval, (unsigned)c->mstatus);
}

Context* __am_irq_handle(Context *c) {
  // 即使未注册处理器，也必须完成异常分类和 ECALL 的 PC 推进，避免重复陷入。
  Event ev = {0};
  ev.cause = c->mcause;
  switch (c->mcause) {
    case 0:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("misaligned instruction target");
      }
      break;
    case 1:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("instruction fetch rejected by memory");
      }
      break;
    case 2:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("illegal or unsupported instruction/CSR access");
      }
      break;
    case 3:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("unexpected EBREAK or debug trigger");
      }
      break;
    case 4:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("misaligned load address");
      }
      break;
    case 5:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("load rejected by memory or device");
      }
      break;
    case 6:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("misaligned store/AMO address");
      }
      break;
    case 7:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("store/AMO rejected by memory or device");
      }
      break;
    case 8:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("unexpected U-mode ECALL");
      }
      break;
    case 9:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        panic("unexpected S-mode ECALL");
      }
      break;
    case 11:
      ev.event = (c->GPR1 == (uintptr_t)-1) ? EVENT_YIELD : EVENT_SYSCALL;
      c->mepc += 4;
      break;
    case 12:
      ev.event = EVENT_PAGEFAULT;
      if (!user_handler) {
        print_trap_context(c);
        panic("instruction translation or execute permission failed");
      }
      break;
    case 13:
      ev.event = EVENT_PAGEFAULT;
      if (!user_handler) {
        print_trap_context(c);
        panic("load translation or read permission failed");
      }
      break;
    case 15:
      ev.event = EVENT_PAGEFAULT;
      if (!user_handler) {
        print_trap_context(c);
        panic("store translation or write permission failed");
      }
      break;
    case MCAUSE_INTERRUPT_BIT | 3:
      ev.event = EVENT_IRQ_IODEV;
      if (!user_handler) {
        print_trap_context(c);
        panic("unhandled machine software interrupt");
      }
      break;
    case MCAUSE_INTERRUPT_BIT | 7:
      ev.event = EVENT_IRQ_TIMER;
      if (!user_handler) {
        print_trap_context(c);
        panic("unhandled machine timer interrupt");
      }
      break;
    case MCAUSE_INTERRUPT_BIT | 11:
      ev.event = EVENT_IRQ_IODEV;
      if (!user_handler) {
        print_trap_context(c);
        panic("unhandled machine external interrupt");
      }
      break;
    default:
      ev.event = EVENT_ERROR;
      if (!user_handler) {
        print_trap_context(c);
        if ((c->mcause & MCAUSE_INTERRUPT_BIT) != 0) {
          panic("unknown interrupt cause");
        } else {
          panic("unknown exception cause");
        }
      }
      break;
  }

  if (user_handler) {
    c = user_handler(ev, c);
    assert(c != NULL);
  }

  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // mtvec 使用 direct 模式，所有同步异常进入同一汇编保存入口。
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

  // 保存上层处理器，由 __am_irq_handle 在完整上下文上调用。
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  // 上下文按 16 字节对齐，确保 trap.S 调用 C 函数时符合 RISC-V ABI。
  uintptr_t top = (uintptr_t)kstack.end & ~(uintptr_t)0xf;
  Context *c = (Context *)(top - sizeof(Context));
  memset(c, 0, sizeof(*c));
  c->mepc = (uintptr_t)entry;
  // mret 后继续运行在 M-mode；runner 暂不提供用户态地址空间。
  c->mstatus = MSTATUS_MPP_M;
  // 新上下文不会经过 _start，必须显式继承当前 global pointer。否则编译器
  // 在 entry 中生成的 gp-relative 访问会以零为基址，首次切换后立即访存异常。
  uintptr_t gp;
  asm volatile("mv %0, gp" : "=r"(gp));
  c->gpr[3] = gp;
  c->gpr[10] = (uintptr_t)arg;
  return c;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, -1; ecall");
#else
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  uintptr_t mstatus;
  asm volatile("csrr %0, mstatus" : "=r"(mstatus));
  return (mstatus & (1u << 3)) != 0;
}

void iset(bool enable) {
  if (enable) {
    asm volatile("csrsi mstatus, 8");
  } else {
    asm volatile("csrci mstatus, 8");
  }
}
