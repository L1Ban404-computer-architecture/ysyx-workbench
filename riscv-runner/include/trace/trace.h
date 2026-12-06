#pragma once

#include <stdbool.h>
#include <stdio.h>

#include <model/model.h>

enum { DEFAULT_RETIRE_TRACE_DEPTH = 1024 };

typedef struct {
  const char *name;
  rv_sim_reg_kind_t kind;
  uint32_t index;
} TraceRegisterTarget;

typedef struct {
  uint64_t begin;
  uint64_t end; // 区间为 [begin, end)，最后一个字节在 end - 1。
} TraceMemoryTarget;

typedef struct {
  bool enable_mtrace;
  bool enable_insttrace;
  TraceRegisterTarget *regs;
  size_t reg_count;
  TraceMemoryTarget *mems;
  size_t mem_count;
  const char *retire_path;
  size_t retire_depth;
} TraceOptions;

typedef struct {
  const TraceOptions *options;
  FILE *text;
  FILE *mtrace;
  FILE *insttrace;
  // 这里只留最近的几条退休记录，退出时按原来的执行顺序写出。
  rv_sim_retire_trace_t *history;
  size_t retire_count;
  size_t oldest_retire; // 缓冲区写满后，下次从这个位置覆盖。
} TraceOutputs;

void trace_open(TraceOutputs *trace, const char *dir, const TraceOptions *options);
void trace_close(TraceOutputs *trace);
void trace_record_retire(TraceOutputs *trace, const rv_sim_retire_trace_t *retire);
bool trace_dump_retire(const TraceOutputs *trace);
bool trace_write_retire(const TraceOutputs *trace, const LoadedModel *dut,
                        const rv_sim_retire_trace_t *retire);
bool trace_write_instruction(FILE *file, const LoadedModel *dut,
                             const rv_sim_retire_trace_t *retire);
