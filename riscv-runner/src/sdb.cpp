#include "sdb.h"

#include <cerrno>
#include <cinttypes>
#include <cctype>
#include <cstdio>
#include <cstdlib>

#include <iostream>
#include <sstream>
#include <string>

#include "interrupt.h"
#include "loaded_model.h"
#include "runner.h"
#include "rv_contract.h"

namespace {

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
  if (text.empty() || text[0] == '-') return false;
  errno = 0;
  char *end = nullptr;
  const unsigned long long value = std::strtoull(text.c_str(), &end, 0);
  if (errno != 0 || end == text.c_str() || *end != '\0') return false;
  *out = static_cast<uint64_t>(value);
  return true;
}

bool ParseOneU64(const std::string &arguments, uint64_t *out) {
  std::istringstream input(arguments);
  std::string value;
  std::string extra;
  return (input >> value) && !(input >> extra) && ParseU64(value, out);
}

uint32_t MemoryDataMask(uint8_t size) {
  return size == 4 ? UINT32_MAX : (uint32_t{1} << (size * 8)) - 1;
}

}  // namespace

SdbContext::SdbContext(LoadedModel &dut, Executor &executor)
    : dut_(dut), executor_(executor) {}

int SdbContext::MainLoop() {
  PrintHelp();
  while (true) {
    if (InterruptRequested()) {
      return executor_.RequestQuit();
    }
    std::printf("(runner) ");
    std::fflush(stdout);
    std::string line;
    if (!std::getline(std::cin, line)) {
      return executor_.RequestQuit(InterruptRequested()
                                       ? "interrupted by user"
                                       : "debugger input closed");
    }
    line = Trim(line);
    if (line.empty()) continue;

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
      const int rc = Continue();
      if (rc != 0 || executor_.finished()) return rc;
    } else if (command == "si" || command == "n") {
      uint64_t count = 1;
      if (!arguments.empty() && !ParseOneU64(arguments, &count)) {
        std::printf("usage: %s [N]\n", command.c_str());
        continue;
      }
      const int rc = StepN(count);
      if (rc != 0 || executor_.finished()) return rc;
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
          !ParseU64(count_text, &count) ||
          !ParseU64(address_text, &address)) {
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

int SdbContext::Continue() {
  while (true) {
    const int rc = executor_.Step();
    if (rc != 0 || executor_.finished()) return rc;
    if (CheckWatchpoints()) return 0;
  }
}

int SdbContext::StepN(uint64_t n) {
  for (uint64_t i = 0; i < n; ++i) {
    const int rc = executor_.Step();
    if (rc != 0 || executor_.finished()) return rc;
    if (CheckWatchpoints()) return 0;
  }
  return 0;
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

  for (uint32_t i = 0; i < CONFIG_GPR_COUNT; ++i) {
    uint64_t value = 0;
    if (dut_.ReadRegister(RV_SIM_REG_GPR, i, &value) != 0) {
      std::printf("x%-2u <unavailable>%c", i,
                  (i + 1) % 4 == 0 ? '\n' : ' ');
      continue;
    }
    std::printf("x%-2u 0x%08" PRIx32 "%c", i, static_cast<uint32_t>(value),
                (i + 1) % 4 == 0 ? '\n' : ' ');
  }
  if (CONFIG_GPR_COUNT % 4 != 0) std::printf("\n");
}

void SdbContext::PrintState() {
  std::printf("state   %s\n", executor_.state_name());
  const rv_sim_retire_trace_t *trace = executor_.last_trace();
  if (trace == nullptr) {
    std::printf("instid  unavailable\n");
    std::printf("last retire unavailable\n");
  } else {
    std::printf("instid  %" PRIu64 "\n", trace->instid);
    std::printf("instr   pc=0x%08" PRIx32 " instr=0x%08" PRIx32 "\n",
                trace->pc, trace->instr);
    if (trace->gpr_we != 0) {
      std::printf("gpr     x%u <- 0x%08" PRIx32 "\n",
                  static_cast<unsigned>(trace->gpr_waddr), trace->gpr_wdata);
    } else {
      std::printf("gpr     none\n");
    }
    if (trace->mem_op != RV_SIM_MEM_NONE) {
      std::printf("memory  %s size=%u addr=0x%08" PRIx32
                  " %s 0x%08" PRIx32 "\n",
                  trace->mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
                  static_cast<unsigned>(trace->mem_size), trace->mem_addr,
                  trace->mem_op == RV_SIM_MEM_WRITE ? "<-" : "->",
                  trace->mem_data & MemoryDataMask(trace->mem_size));
    } else {
      std::printf("memory  none\n");
    }
    std::printf("csr     mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
                " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32
                " mtval=0x%08" PRIx32 "\n",
                trace->csr.mstatus, trace->csr.mtvec, trace->csr.mepc,
                trace->csr.mcause, trace->csr.mtval);
  }
}

void SdbContext::PrintMemory(uint64_t addr, uint64_t count) {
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
  if (watchpoints_.empty()) return false;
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
  std::printf(
      "Commands:\n"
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
