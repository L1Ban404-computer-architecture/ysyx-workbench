#include <trace/trace.h>

#include <err.h>
#include <inttypes.h>
#include <stdlib.h>

#include <utils/host.h>
#include <utils/log.h>

void trace_open(TraceOutputs *trace, const char *dir, const TraceOptions *options) {
  *trace = (TraceOutputs){.options = options};
  if (options->retire_path) {
    trace->history = calloc(options->retire_depth, sizeof(*trace->history));
    if (!trace->history) err(EXIT_FAILURE, "allocate retire trace");
  }
  if (options->reg_count || options->mem_count) {
    trace->text = open_log_file(dir, "runner-trace.log", "w");
    fprintf(trace->text, "trace enabled: %zu register target(s), %zu memory target(s)\n",
            options->reg_count, options->mem_count);
    fflush(trace->text);
  }
  if (options->enable_mtrace) {
    trace->mtrace = open_log_file(dir, "runner-mtrace.bin", "wb");
  }
  if (options->enable_insttrace) {
    trace->insttrace = open_log_file(dir, "runner-insttrace.bin", "wb");
  }
}

void trace_close(TraceOutputs *trace) {
  if (trace->text) fclose(trace->text);
  if (trace->mtrace) fclose(trace->mtrace);
  if (trace->insttrace) fclose(trace->insttrace);
  free(trace->history);
}

static void write_text_trace(FILE *file, const TraceOptions *options,
                             const rv_sim_retire_trace_t *retire) {
  bool wrote = false;
  for (size_t i = 0; i < options->reg_count; ++i) {
    const TraceRegisterTarget *target = &options->regs[i];
    if (target->kind == RV_SIM_REG_PC) {
      fprintf(file, "instid=%" PRIu64 " pc=0x%08" PRIx32 " retired\n",
              retire->instid, retire->pc);
      wrote = true;
    } else if (retire->gpr_we && retire->gpr_waddr == target->index) {
      fprintf(file, "instid=%" PRIu64 " %s <- 0x%08" PRIx32 "\n",
              retire->instid, target->name, retire->gpr_wdata);
      wrote = true;
    }
  }

  if (retire->mem_op != RV_SIM_MEM_NONE) {
    // 哪怕只碰到目标区间的一个字节，也把整次访存记下来。
    uint64_t begin = retire->mem_addr;
    uint64_t end = begin + retire->mem_size;
    for (size_t i = 0; i < options->mem_count; ++i) {
      const TraceMemoryTarget *target = &options->mems[i];
      if (end <= target->begin || target->end <= begin) continue;

      fprintf(file,
              "instid=%" PRIu64 " pc=0x%08" PRIx32 " mem[0x%016" PRIx64
              ",%" PRIu64 "] observed %s"
              " addr=0x%08" PRIx32 " size=%u data=0x%08" PRIx32 "\n",
              retire->instid, retire->pc, target->begin, target->end - target->begin,
              retire->mem_op == RV_SIM_MEM_WRITE ? "write" : "read",
              retire->mem_addr, (unsigned)retire->mem_size,
              retire->mem_data & retire_memory_mask(retire->mem_size));
      wrote = true;
    }
  }
  if (wrote) fflush(file);
}

bool trace_write_retire(const TraceOutputs *trace, const LoadedModel *dut,
                        const rv_sim_retire_trace_t *retire) {
  if (trace->mtrace && retire->mem_op != RV_SIM_MEM_NONE) {
    // mtrace 只记地址，每次访存占 4 个字节。
    uint8_t bytes[4];
    write_le(bytes, sizeof(bytes), retire->mem_addr);
    fwrite(bytes, 1, sizeof(bytes), trace->mtrace);
  }
  if (trace->insttrace && !trace_write_instruction(trace->insttrace, dut, retire)) {
    return false;
  }
  if (trace->text) write_text_trace(trace->text, trace->options, retire);
  return true;
}
