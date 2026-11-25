#include "debugger.h"

#include <cctype>
#include <cerrno>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>

#include <iostream>
#include <sstream>
#include <string>

#include "execution.h"
#include "model.h"
#include "watchpoint.h"

namespace {

// 一次调试会话持有自己的观察点，模型的执行和结束由 Executor 管理。
class SdbContext {
public:
  SdbContext(DebugAccess &dut, uint32_t gpr_count, Executor &executor);
  void MainLoop();

private:
  void Continue();
  void StepN(uint64_t n);
  void PrintRegisters();
  void PrintState();
  void PrintMemory(uint64_t addr, uint64_t count);
  void AddWatchpoint(const std::string &expression);
  void PrintWatchpoints() const;
  void DeleteWatchpoint(uint64_t id);
  bool CheckWatchpoints();
  void PrintHelp() const;

  DebugAccess &dut_;
  uint32_t gpr_count_;
  Executor &executor_;
  WatchpointManager watchpoints_;
};

std::string Trim(const std::string &text) {
  size_t begin = 0;
  while (begin < text.size() &&
         std::isspace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  size_t end = text.size();
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(begin, end - begin);
}

bool ParseU64(const std::string &text, uint64_t *out) {
  if (text.empty() || text[0] == '-')
    return false;
  errno = 0;
  char *end = nullptr;
  const unsigned long long value = std::strtoull(text.c_str(), &end, 0);
  if (errno != 0 || end == text.c_str() || *end != '\0')
    return false;
  *out = static_cast<uint64_t>(value);
  return true;
}

bool ParseOneU64(const std::string &arguments, uint64_t *out) {
  std::istringstream input(arguments);
  std::string value;
  std::string extra;
  return (input >> value) && !(input >> extra) && ParseU64(value, out);
}

SdbContext::SdbContext(DebugAccess &dut, uint32_t gpr_count, Executor &executor)
    : dut_(dut), gpr_count_(gpr_count), executor_(executor) {}

void SdbContext::MainLoop() {
  PrintHelp();
  while (!executor_.finished()) {
    if (executor_.interrupt_requested()) {
      return executor_.RequestQuit();
    }
    std::printf("(runner) ");
    std::fflush(stdout);
    std::string line;
    if (!std::getline(std::cin, line)) {
      // 阻塞输入可能因 SIGINT 返回，也可能因输入流结束返回。
      if (executor_.interrupt_requested())
        return executor_.RequestQuit();
      return executor_.RequestQuit("debugger input closed");
    }
    line = Trim(line);
    if (line.empty())
      continue;

    // 仅拆出命令名，保留参数中的空格供表达式解析。
    const size_t split = line.find_first_of(" \t");
    const std::string command = line.substr(0, split);
    const std::string arguments =
        split == std::string::npos ? "" : Trim(line.substr(split + 1));

    if (command == "help") {
      PrintHelp();
    } else if (command == "q") {
      if (!arguments.empty()) {
        std::printf("usage: q\n");
        continue;
      }
      return executor_.RequestQuit("quit from debugger");
    } else if (command == "c") {
      if (!arguments.empty()) {
        std::printf("usage: c\n");
        continue;
      }
      Continue();
    } else if (command == "si" || command == "n") {
      uint64_t count = 1;
      if (!arguments.empty() && !ParseOneU64(arguments, &count)) {
        std::printf("usage: %s [N]\n", command.c_str());
        continue;
      }
      StepN(count);
    } else if (command == "info") {
      if (arguments == "r") {
        PrintRegisters();
      } else if (arguments == "s") {
        PrintState();
      } else if (arguments == "w") {
        PrintWatchpoints();
      } else {
        std::printf("usage: info r|s|w\n");
      }
    } else if (command == "x") {
      std::istringstream input(arguments);
      std::string count_text;
      std::string address_text;
      std::string extra;
      uint64_t count = 0;
      uint64_t address = 0;
      if (!(input >> count_text >> address_text) || (input >> extra) ||
          !ParseU64(count_text, &count) || !ParseU64(address_text, &address)) {
        std::printf("usage: x N ADDR\n");
        continue;
      }
      PrintMemory(address, count);
    } else if (command == "w") {
      if (arguments.empty()) {
        std::printf("usage: w EXPR\n");
        continue;
      }
      AddWatchpoint(arguments);
    } else if (command == "d") {
      uint64_t id = 0;
      if (!ParseOneU64(arguments, &id)) {
        std::printf("usage: d ID\n");
        continue;
      }
      DeleteWatchpoint(id);
    } else {
      std::printf("unknown command '%s'\n", command.c_str());
    }
  }
}

void SdbContext::Continue() {
  while (true) {
    executor_.Step();
    // 最终结果优先于观察点。观察点触发时结束本次命令并回到提示符。
    if (executor_.finished() || CheckWatchpoints())
      return;
  }
}

void SdbContext::StepN(uint64_t n) {
  // 单步 N 条也在每个退休边界检查观察点，命中时可提前暂停。
  for (uint64_t i = 0; i < n; ++i) {
    executor_.Step();
    if (executor_.finished() || CheckWatchpoints())
      return;
  }
}

void SdbContext::PrintRegisters() {
  uint64_t pc = 0;
  const int pc_rc = dut_.ReadRegister(RV_SIM_REG_PC, 0, &pc);
  if (pc_rc != 0) {
    std::printf(pc_rc == ENOSYS ? "model does not support register reads\n"
                                : "failed to read pc\n");
    return;
  }
  std::printf("pc  0x%08" PRIx32 "\n", static_cast<uint32_t>(pc));

  for (uint32_t i = 0; i < gpr_count_; ++i) {
    uint64_t value = 0;
    if (dut_.ReadRegister(RV_SIM_REG_GPR, i, &value) != 0) {
      std::printf("x%-2u <unavailable>%c", i, (i + 1) % 4 == 0 ? '\n' : ' ');
      continue;
    }
    std::printf("x%-2u 0x%08" PRIx32 "%c", i, static_cast<uint32_t>(value),
                (i + 1) % 4 == 0 ? '\n' : ' ');
  }
  if (gpr_count_ % 4 != 0)
    std::printf("\n");
}

void SdbContext::PrintState() {
  // 显示上一条退休记录，info r 读取模型当前寄存器。
  std::printf("state   %s\n", executor_.state_name());
  const auto &retire = executor_.last_retire();
  if (!retire) {
    std::printf("instid  unavailable\n");
    std::printf("last retire unavailable\n");
  } else {
    std::printf("instid  %" PRIu64 "\n", retire->instid);
    std::printf("instr   pc=0x%08" PRIx32 " instr=0x%08" PRIx32 "\n",
                retire->pc, retire->instr);
    if (retire->gpr_we != 0) {
      std::printf("gpr     x%u <- 0x%08" PRIx32 "\n",
                  static_cast<unsigned>(retire->gpr_waddr), retire->gpr_wdata);
    } else {
      std::printf("gpr     none\n");
    }
    if (retire->mem_op != RV_SIM_MEM_NONE) {
      std::printf("memory  %s size=%u addr=0x%08" PRIx32 " %s 0x%08" PRIx32
                  "\n",
                  retire->mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
                  static_cast<unsigned>(retire->mem_size), retire->mem_addr,
                  retire->mem_op == RV_SIM_MEM_WRITE ? "<-" : "->",
                  retire->mem_data & RetireMemoryDataMask(retire->mem_size));
    } else {
      std::printf("memory  none\n");
    }
    std::printf("csr     mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
                " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32
                " mtval=0x%08" PRIx32 "\n",
                retire->csr.mstatus, retire->csr.mtvec, retire->csr.mepc,
                retire->csr.mcause, retire->csr.mtval);
  }
}

void SdbContext::PrintMemory(uint64_t addr, uint64_t count) {
  // x 按 32 位字递增地址，并将模型提供的字节按小端序显示。
  for (uint64_t i = 0; i < count; ++i) {
    if (i > (UINT64_MAX - addr) / sizeof(uint32_t)) {
      std::printf("memory range overflows address space\n");
      return;
    }
    const uint64_t current = addr + i * sizeof(uint32_t);
    uint8_t bytes[4] = {};
    const int rc = dut_.ReadMemory(current, bytes, sizeof(bytes));
    if (rc == ENOSYS) {
      std::printf("model does not support memory reads\n");
      return;
    }
    if (rc != 0) {
      std::printf("failed to read memory at 0x%016" PRIx64 "\n", current);
      return;
    }
    const uint32_t value = static_cast<uint32_t>(bytes[0]) |
                           static_cast<uint32_t>(bytes[1]) << 8 |
                           static_cast<uint32_t>(bytes[2]) << 16 |
                           static_cast<uint32_t>(bytes[3]) << 24;
    std::printf("0x%016" PRIx64 ": 0x%08" PRIx32 "\n", current, value);
  }
}

void SdbContext::AddWatchpoint(const std::string &expression) {
  const WatchpointCreateResult result = watchpoints_.Add(expression, dut_);
  if (!result.ok) {
    std::printf("cannot create watchpoint: %s\n", result.error.c_str());
    return;
  }
  std::printf("watchpoint %" PRIu64 ": %s (initial=0x%08" PRIx32 ")\n",
              result.watchpoint.id, result.watchpoint.expression.c_str(),
              result.watchpoint.baseline);
  if (!result.has_dynamic_dependency) {
    std::printf("warning: expression has no register or memory dependency\n");
  }
}

void SdbContext::PrintWatchpoints() const {
  const std::vector<WatchpointInfo> watchpoints = watchpoints_.List();
  if (watchpoints.empty()) {
    std::printf("no watchpoints\n");
    return;
  }
  for (const WatchpointInfo &watchpoint : watchpoints) {
    std::printf("%" PRIu64 "  0x%08" PRIx32 "  %s\n", watchpoint.id,
                watchpoint.baseline, watchpoint.expression.c_str());
  }
}

void SdbContext::DeleteWatchpoint(uint64_t id) {
  if (!watchpoints_.Remove(id)) {
    std::printf("watchpoint %" PRIu64 " does not exist\n", id);
    return;
  }
  std::printf("watchpoint %" PRIu64 " deleted\n", id);
}

bool SdbContext::CheckWatchpoints() {
  if (watchpoints_.empty())
    return false;
  const std::vector<WatchpointEvent> events = watchpoints_.Check(dut_);
  for (const WatchpointEvent &event : events) {
    if (event.kind == WatchpointEvent::Kind::kChanged) {
      std::printf("watchpoint %" PRIu64 " changed: %s\n"
                  "  old = 0x%08" PRIx32 "\n  new = 0x%08" PRIx32 "\n",
                  event.id, event.expression.c_str(), event.old_value,
                  event.new_value);
    } else {
      std::printf("watchpoint %" PRIu64 " evaluation failed: %s\n  %s\n",
                  event.id, event.expression.c_str(), event.error.c_str());
    }
  }
  return !events.empty();
}

void SdbContext::PrintHelp() const {
  std::printf("Commands:\n"
              "  help        show this message\n"
              "  c           continue execution\n"
              "  q           quit runner\n"
              "  si [N]      execute one or N instructions\n"
              "  n [N]       alias of si\n"
              "  info r      print pc and general registers\n"
              "  info s      print runner state and last retire details\n"
              "  info w      list expression watchpoints\n"
              "  x N ADDR    read N 32-bit words from memory\n"
              "  w EXPR      stop when an RV32 expression changes\n"
              "  d ID        delete a watchpoint\n");
}

} // namespace

void RunDebugger(DebugAccess &dut, uint32_t gpr_count, Executor &executor) {
  SdbContext sdb(dut, gpr_count, executor);
  sdb.MainLoop();
}
