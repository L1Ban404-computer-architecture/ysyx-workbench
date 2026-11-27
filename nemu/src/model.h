#ifndef NEMU_MODEL_H
#define NEMU_MODEL_H

#include <riscv_sim_api.h>

#include "device/device.h"
#include "isa.h"
#include "memory/storage.h"

struct rv_sim_model {
  CPU_state cpu;
  AddressSpace space;
  Storage storage;
  Logger logger;
  Devices devices;
  uint64_t instid;
  bool quit_pending;
};

// model 由调用方零初始化。初始化失败后仍可用 model_destroy 清理。
int model_init(rv_sim_model_t *model, const rv_sim_runtime_config_t *config,
               const void *image, size_t size);
void model_destroy(rv_sim_model_t *model);

int model_exec_once(rv_sim_model_t *model, rv_sim_retire_trace_t *out);
int model_apply_retire(rv_sim_model_t *model, const rv_sim_retire_trace_t *retire);
int model_read_register(const rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                        uint32_t index, uint64_t *out);

#endif
