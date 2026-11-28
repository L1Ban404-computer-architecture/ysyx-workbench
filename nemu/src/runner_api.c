#include "model/model.h"

#include <stdlib.h>

// 共享库默认隐藏内部符号，只导出 runner 的 C 接口。
#define RV_SIM_EXPORT __attribute__((visibility("default")))

// 创建成功即返回可执行的模型，失败时先释放已初始化的资源。
RV_SIM_EXPORT rv_sim_model_t *
rv_sim_create_with_image(const rv_sim_runtime_config_t *config,
                         const void *image, size_t size) {
  rv_sim_model_t *model = malloc(sizeof(*model));
  if (model == NULL)
    abort();
  *model = (rv_sim_model_t){0};
  if (model_init(model, config, image, size) != 0) {
    model_destroy(model);
    abort();
  }
  return model;
}

RV_SIM_EXPORT int rv_sim_execute_instruction(rv_sim_model_t *model,
                                             rv_sim_retire_trace_t *out) {
  return model_exec_once(model, out);
}

RV_SIM_EXPORT int rv_sim_execute_behavior(rv_sim_model_t *model,
                                          const rv_sim_retire_trace_t *retire) {
  return model_apply_retire(model, retire);
}

RV_SIM_EXPORT int rv_sim_read_register(rv_sim_model_t *model,
                                       rv_sim_reg_kind_t kind, uint32_t index,
                                       uint64_t *out) {
  return model_read_register(model, kind, index, out);
}

RV_SIM_EXPORT int rv_sim_read_memory(rv_sim_model_t *model, uint64_t address,
                                     void *buffer, size_t size) {
  return storage_debug_read(&model->space, address, buffer, size);
}

RV_SIM_EXPORT void rv_sim_destroy(rv_sim_model_t *model) {
  model_destroy(model);
}
