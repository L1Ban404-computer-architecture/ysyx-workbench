#include <trace/trace.h>

#include <errno.h>
#include <inttypes.h>
#include <string.h>

#include <utils/log.h>

static void write_retire_record(FILE *file, const rv_sim_retire_trace_t *retire) {
  fprintf(file,
          "instid=%" PRIu64 " pc=0x%08" PRIx32 " instr=0x%08" PRIx32
          " skip_difftest=%u",
          retire->instid, retire->pc, retire->instr, (unsigned)retire->skip_difftest);

  if (retire->gpr_we) {
    fprintf(file, " gpr=x%u gpr_data=0x%08" PRIx32,
            (unsigned)retire->gpr_waddr, retire->gpr_wdata);
  } else {
    fputs(" gpr=none", file);
  }

  if (retire->mem_op != RV_SIM_MEM_NONE) {
    fprintf(file, " mem=%s mem_size=%u mem_addr=0x%08" PRIx32 " mem_data=0x%08" PRIx32,
            retire->mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
            (unsigned)retire->mem_size, retire->mem_addr,
            retire->mem_data & retire_memory_mask(retire->mem_size));
  } else {
    fputs(" mem=none", file);
  }

  if (retire->redirect_valid) {
    fprintf(file, " redirect=0x%08" PRIx32, retire->redirect_target_pc);
  } else {
    fputs(" redirect=none", file);
  }

  fprintf(file, " mstatus=0x%08" PRIx32 " mtvec=0x%08" PRIx32
          " mepc=0x%08" PRIx32 " mcause=0x%08" PRIx32 " mtval=0x%08" PRIx32 "\n",
          retire->csr.mstatus, retire->csr.mtvec, retire->csr.mepc,
          retire->csr.mcause, retire->csr.mtval);
}

void trace_record_retire(TraceOutputs *trace, const rv_sim_retire_trace_t *retire) {
  if (!trace->history) return;

  if (trace->retire_count < trace->options->retire_depth) {
    trace->history[trace->retire_count++] = *retire;
    return;
  }
  // 写满后用新记录覆盖最旧的一条，再把最旧位置往后挪一格。
  trace->history[trace->oldest_retire] = *retire;
  if (++trace->oldest_retire == trace->retire_count) trace->oldest_retire = 0;
}

bool trace_dump_retire(const TraceOutputs *trace) {
  const char *path = trace->options->retire_path;
  if (!path) return true;

  FILE *file = fopen(path, "w");
  if (!file) {
    runner_log(true, "cannot open retire trace '%s': %s\n", path, strerror(errno));
    return false;
  }

  // 缓冲区转过一圈以后，第 0 项未必最早，得从 oldest_retire 开始写。
  size_t index = trace->oldest_retire;
  for (size_t i = 0; i < trace->retire_count; ++i) {
    write_retire_record(file, &trace->history[index]);
    if (++index == trace->retire_count) index = 0;
  }

  int error = ferror(file) ? errno : 0;
  // 还有数据可能留在缓冲区里，关闭文件时也可能报写入错误。
  if (fclose(file) != 0) error = errno;
  if (error) {
    runner_log(true, "cannot write retire trace '%s': %s\n", path, strerror(error));
    return false;
  }
  return true;
}
