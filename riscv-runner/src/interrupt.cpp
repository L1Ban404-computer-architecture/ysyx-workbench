#include "interrupt.h"

#include <csignal>

namespace {

// sig_atomic_t 是信号处理器和正常控制流之间唯一安全的共享状态。
volatile std::sig_atomic_t g_interrupt_requested = 0;

void HandleSigint(int) { g_interrupt_requested = 1; }

}  // namespace

bool InstallInterruptHandler() {
  struct sigaction action = {};
  action.sa_handler = HandleSigint;
  sigemptyset(&action.sa_mask);
  // 不使用 SA_RESTART，SDB 的 fgets 才能因 Ctrl-C 返回并检查请求标志。
  action.sa_flags = 0;
  return sigaction(SIGINT, &action, nullptr) == 0;
}

void ClearInterruptRequest() { g_interrupt_requested = 0; }

bool InterruptRequested() { return g_interrupt_requested != 0; }
