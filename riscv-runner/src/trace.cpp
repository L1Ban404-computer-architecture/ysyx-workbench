#include "trace.h"

#include <cinttypes>
#include <cstdio>

#include "logger.h"

TraceManager::~TraceManager() {
  if (log_ != nullptr) {
    std::fclose(log_);
  }
}

bool TraceManager::Initialize(const RunOptions &options) {
  regs_ = options.trace_regs;
  mems_ = options.trace_mems;

  const std::string log_path = options.log_dir + "/runner-trace.log";
  log_ = std::fopen(log_path.c_str(), "w");
  if (log_ == nullptr) {
    RunnerLog(true, "cannot open trace log %s\n", log_path.c_str());
    return false;
  }

  std::fprintf(log_,
               "trace enabled: %zu register target(s), %zu memory target(s)\n",
               regs_.size(), mems_.size());
  std::fflush(log_);
  return true;
}

void TraceManager::OnInstruction(const rv_sim_retire_trace_t &trace) {
  if (log_ == nullptr)
    return;

  bool wrote = false;

  // 寄存器观察点直接过滤退休 PC 和 GPR 写回，不回读寄存器值。
  for (const TraceRegisterTarget &target : regs_) {
    if (target.kind == TraceRegisterTarget::Kind::kPc) {
      std::fprintf(log_, "instid=%" PRIu64 " pc=0x%08" PRIx32 " retired\n",
                   trace.instid, trace.pc);
      wrote = true;
    } else if (trace.gpr_we != 0 && trace.gpr_waddr == target.index) {
      std::fprintf(log_, "instid=%" PRIu64 " %s <- 0x%08" PRIx32 "\n",
                   trace.instid, target.name.c_str(), trace.gpr_wdata);
      wrote = true;
    }
  }

  if (trace.mem_op == RV_SIM_MEM_NONE || trace.mem_size == 0) {
    if (wrote) std::fflush(log_);
    return;
  }

  const uint32_t access_begin = trace.mem_addr;
  const uint32_t access_end = access_begin + trace.mem_size;

  for (const TraceMemoryTarget &target : mems_) {
    if (access_end <= target.begin || target.end <= access_begin)
      continue;

    std::fprintf(
        log_,
        "instid=%" PRIu64 " pc=0x%08" PRIx32 " mem[0x%016" PRIx32 ",%" PRIu32
        "] observed %s"
        " addr=0x%08" PRIx32 " size=%u data=0x%08" PRIx32 "\n",
        trace.instid, trace.pc, target.begin, target.end - target.begin,
        trace.mem_op == RV_SIM_MEM_WRITE ? "write" : "read", trace.mem_addr,
        static_cast<unsigned>(trace.mem_size),
        trace.mem_data &
            (trace.mem_size == 4 ? UINT32_MAX
                                 : (uint32_t{1} << (trace.mem_size * 8)) - 1));
    wrote = true;
  }
  if (wrote) std::fflush(log_);
}
