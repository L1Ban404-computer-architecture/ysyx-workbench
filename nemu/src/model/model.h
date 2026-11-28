#ifndef NEMU_MODEL_H
#define NEMU_MODEL_H

#include <riscv_sim_api.h>

#include "device/device.h"
#include "isa/state.h"
#include "memory/paddr.h"
#include "memory/storage.h"
#include "utils/log.h"

// runner 持有不透明句柄，模型独立拥有执行和设备状态。
struct rv_sim_model {
  CPU_state cpu;
  AddressSpace space;
  Storage storage;
  Logger logger;
  Devices devices;
  uint64_t instid; // 单步执行和退休回放共用的序号
  bool quit_pending;
};

// model 由调用方零初始化。初始化失败后仍可用 model_destroy 清理。
int model_init(rv_sim_model_t *model, const rv_sim_runtime_config_t *config,
               const void *image, size_t size);
void model_destroy(rv_sim_model_t *model);

// 每次成功执行都输出一条完整的退休记录。
int model_exec_once(rv_sim_model_t *model, rv_sim_retire_trace_t *out);

// 用已有的退休记录同步内存和 CPU 状态。
int model_apply_retire(rv_sim_model_t *model,
                       const rv_sim_retire_trace_t *retire);
int model_read_register(const rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                        uint32_t index, uint64_t *out);

#endif
