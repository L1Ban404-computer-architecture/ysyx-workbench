#include "trace_internal.h"

#include <err.h>
#include <inttypes.h>
#include <stdlib.h>

#include <utils/log.h>

static const char filename[] = "runner-regtrace.log";

struct RegTrace {
  FILE *file;
  const TraceRegisterTarget *targets;
  size_t count;
};

RegTrace *regtrace_open(const char *dir, const TraceRegisterTarget *targets, size_t count) {
  RegTrace *trace = malloc(sizeof(*trace));
  if (!trace) err(EXIT_FAILURE, "allocate regtrace");
  *trace = (RegTrace){
      .file = open_log_file(dir, filename, "w"),
      .targets = targets,
      .count = count,
  };
  return trace;
}

void regtrace_record(const RegTrace *trace, const rv_sim_retire_trace_t *retire) {
  FILE *file = trace->file;
  bool wrote = false;
  for (size_t i = 0; i < trace->count; ++i) {
    const TraceRegisterTarget *target = &trace->targets[i];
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
  if (wrote) fflush(file);
}

bool regtrace_close(RegTrace *trace) {
  bool ok = close_log_file(trace->file, filename);
  free(trace);
  return ok;
}
