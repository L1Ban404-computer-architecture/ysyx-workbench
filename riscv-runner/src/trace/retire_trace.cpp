#include "trace.h"

#include <cerrno>
#include <cinttypes>
#include <cstring>

#include "logger.h"
#include "model.h"

namespace {

void WriteRetireRecord(std::FILE *file, const rv_sim_retire_trace_t &retire) {
  std::fprintf(file,
               "instid=%" PRIu64 " pc=0x%08" PRIx32 " instr=0x%08" PRIx32
               " skip_difftest=%u",
               retire.instid, retire.pc, retire.instr,
               static_cast<unsigned>(retire.skip_difftest));

  if (retire.gpr_we)
    std::fprintf(file, " gpr=x%u gpr_data=0x%08" PRIx32,
                 static_cast<unsigned>(retire.gpr_waddr), retire.gpr_wdata);
  else
    std::fputs(" gpr=none", file);

  if (retire.mem_op != RV_SIM_MEM_NONE) {
    std::fprintf(file,
                 " mem=%s mem_size=%u mem_addr=0x%08" PRIx32
                 " mem_data=0x%08" PRIx32,
                 retire.mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
                 static_cast<unsigned>(retire.mem_size), retire.mem_addr,
                 retire.mem_data & RetireMemoryDataMask(retire.mem_size));
  } else {
    std::fputs(" mem=none", file);
  }

  if (retire.redirect_valid)
    std::fprintf(file, " redirect=0x%08" PRIx32, retire.redirect_target_pc);
  else
    std::fputs(" redirect=none", file);

  std::fprintf(file,
               " mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
               " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32
               " mtval=0x%08" PRIx32 "\n",
               retire.csr.mstatus, retire.csr.mtvec, retire.csr.mepc,
               retire.csr.mcause, retire.csr.mtval);
}

} // namespace

void TraceOutputs::RecordRetirement(const rv_sim_retire_trace_t &retire) {
  if (options_.retire_trace_path.empty())
    return;

  if (retire_trace_.size() < options_.retire_trace_depth) {
    retire_trace_.push_back(retire);
    return;
  }

  retire_trace_[oldest_retire_] = retire;
  if (++oldest_retire_ == retire_trace_.size())
    oldest_retire_ = 0;
}

bool TraceOutputs::DumpRetireTrace() const {
  const auto &path = options_.retire_trace_path;
  if (path.empty())
    return true;

  File file(std::fopen(path.c_str(), "w"), std::fclose);
  if (!file) {
    RunnerLog(true, "cannot open retire trace '%s': %s\n", path.c_str(),
              std::strerror(errno));
    return false;
  }

  for (std::size_t count = 0, index = oldest_retire_;
       count < retire_trace_.size(); ++count) {
    WriteRetireRecord(file.get(), retire_trace_[index]);
    if (std::ferror(file.get())) {
      RunnerLog(true, "cannot write retire trace '%s': %s\n", path.c_str(),
                std::strerror(errno));
      return false;
    }
    if (++index == retire_trace_.size())
      index = 0;
  }

  if (std::fflush(file.get()) != 0) {
    RunnerLog(true, "cannot write retire trace '%s': %s\n", path.c_str(),
              std::strerror(errno));
    return false;
  }
  if (std::fclose(file.release()) != 0) {
    RunnerLog(true, "cannot close retire trace '%s': %s\n", path.c_str(),
              std::strerror(errno));
    return false;
  }
  return true;
}
