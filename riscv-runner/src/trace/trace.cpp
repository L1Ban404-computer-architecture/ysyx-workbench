#include "trace.h"

#include <cinttypes>
#include <cstdio>
#include <filesystem>

#include "model.h"

TraceOutputs::TraceOutputs(const std::string &log_dir,
                           const TraceOptions &options,
                           const rv_sim_model_info_t &info)
    : options_(options), gpr_count_(info.gpr_count) {
  if (!options_.retire_trace_path.empty())
    retire_trace_.reserve(options_.retire_trace_depth);

  const std::filesystem::path output_dir(log_dir);
  if (!options_.regs.empty() || !options_.mems.empty()) {
    OpenTextTrace((output_dir / "runner-trace.log").string());
  }
  if (options_.enable_mtrace) {
    mtrace_.reset(std::fopen((output_dir / "runner-mtrace.bin").c_str(), "wb"));
  }
  if (options_.enable_insttrace) {
    OpenInstructionTrace((output_dir / "runner-insttrace.bin").string(), info);
  }
}

bool TraceOutputs::WriteRetirement(const rv_sim_retire_trace_t &retire,
                                   DebugAccess &dut) {
  if (options_.enable_mtrace && retire.mem_op != RV_SIM_MEM_NONE) {
    WriteMemoryAddressTrace(retire.mem_addr);
  }
  if (options_.enable_insttrace && !WriteInstructionTrace(retire, dut))
    return false;
  if (text_trace_)
    WriteTextTrace(retire);
  return true;
}

void TraceOutputs::OpenTextTrace(const std::string &path) {
  text_trace_.reset(std::fopen(path.c_str(), "w"));
  std::fprintf(text_trace_.get(),
               "trace enabled: %zu register target(s), %zu memory target(s)\n",
               options_.regs.size(), options_.mems.size());
  std::fflush(text_trace_.get());
}

void TraceOutputs::WriteTextTrace(const rv_sim_retire_trace_t &retire) {
  auto *file = text_trace_.get();

  bool wrote = false;

  // 文本轨迹使用模型提供的 instid，直接记录退休 PC 和 GPR 写回值。
  for (const TraceRegisterTarget &target : options_.regs) {
    if (target.kind == TraceRegisterTarget::Kind::kPc) {
      std::fprintf(file, "instid=%" PRIu64 " pc=0x%08" PRIx32 " retired\n",
                   retire.instid, retire.pc);
      wrote = true;
    } else if (retire.gpr_we != 0 && retire.gpr_waddr == target.index) {
      std::fprintf(file, "instid=%" PRIu64 " %s <- 0x%08" PRIx32 "\n",
                   retire.instid, target.name.c_str(), retire.gpr_wdata);
      wrote = true;
    }
  }

  if (retire.mem_op != RV_SIM_MEM_NONE) {
    // 匹配与目标区间重叠的退休访存。
    const uint32_t access_begin = retire.mem_addr;
    const uint32_t access_end = access_begin + retire.mem_size;

    for (const TraceMemoryTarget &target : options_.mems) {
      if (access_end <= target.begin || target.end <= access_begin)
        continue;

      std::fprintf(file,
                   "instid=%" PRIu64 " pc=0x%08" PRIx32 " mem[0x%016" PRIx32
                   ",%" PRIu32 "] observed %s"
                   " addr=0x%08" PRIx32 " size=%u data=0x%08" PRIx32 "\n",
                   retire.instid, retire.pc, target.begin,
                   target.end - target.begin,
                   retire.mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
                   retire.mem_addr, static_cast<unsigned>(retire.mem_size),
                   retire.mem_data & RetireMemoryDataMask(retire.mem_size));
      wrote = true;
    }
  }
  if (wrote)
    std::fflush(file);
}
