#ifndef NEMU_MODEL_H
#define NEMU_MODEL_H

#include <riscv_sim_api.h>

// 创建可执行的模型。失败时释放已分配的资源并返回 NULL。
rv_sim_model_t *model_create(const rv_sim_runtime_config_t *config,
                             const void *image, size_t size);
void model_destroy(rv_sim_model_t *model);

// 每次成功执行都输出一条完整的退休记录。
int model_exec_once(rv_sim_model_t *model, rv_sim_retire_trace_t *out);

// 用已有的退休记录同步内存和 CPU 状态。
int model_apply_retire(rv_sim_model_t *model,
                       const rv_sim_retire_trace_t *retire);
int model_read_register(const rv_sim_model_t *model, rv_sim_reg_kind_t kind,
                        uint32_t index, uint64_t *out);

// 调试读取仅访问普通存储。
int model_read_memory(const rv_sim_model_t *model, uint64_t address,
                      void *buffer, size_t size);

#endif
