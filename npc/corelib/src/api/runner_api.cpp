#include <cerrno>
#include <new>

#include "config/platform.h"

#include "core/model.hpp"

/// C ABI 的不透明句柄实体；公共头中仅前置声明 rv_sim_model_t。
struct rv_sim_model {
  mini_soc::core::Model model;
};

// 工程默认 -fvisibility=hidden；只有稳定 runner ABI 显式导出，内部 C++ 符号不泄露。
#define RV_SIM_EXPORT __attribute__((visibility("default")))

extern "C" {

RV_SIM_EXPORT int rv_sim_create(const rv_sim_runtime_config_t *config,
                                rv_sim_model_t **out) {
  if (config == nullptr || out == nullptr)
    return EINVAL;
  *out = nullptr;
  // RTL 缺少写入完整架构状态的接口，不能作为按退休记录回放行为的 REF。
  if (config->role != RV_SIM_ROLE_DUT)
    return ENOTSUP;
  auto *handle = new (std::nothrow) rv_sim_model();
  if (handle == nullptr)
    return ENOMEM;
  const int rc = handle->model.initialize(*config);
  if (rc != 0) {
    // initialize 失败时不向调用方发布半初始化句柄。
    delete handle;
    return rc;
  }
  *out = handle;
  return 0;
}

RV_SIM_EXPORT int rv_sim_load_image(rv_sim_model_t *model, const void *image,
                                    size_t size) {
  return model == nullptr ? EINVAL : model->model.loadImage(image, size);
}
RV_SIM_EXPORT int rv_sim_reset(rv_sim_model_t *model) {
  if (model == nullptr)
    return EINVAL;
  model->model.reset();
  return 0;
}
RV_SIM_EXPORT int rv_sim_execute_instruction(rv_sim_model_t *model,
                                             rv_sim_retire_trace_t *out_retire) {
  return model == nullptr ? EINVAL : model->model.execute(out_retire);
}
RV_SIM_EXPORT int rv_sim_execute_behavior(rv_sim_model_t *model,
                                          const rv_sim_retire_trace_t *retire) {
  if (model == nullptr || retire == nullptr)
    return EINVAL;
  // DUT 只支持逐指令执行；行为回放需要可写 PC/GPR/CSR 的 reference 后端。
  return ENOSYS;
}
RV_SIM_EXPORT int rv_sim_read_register(rv_sim_model_t *model,
                                       rv_sim_reg_kind_t kind, uint32_t index,
                                       uint64_t *out) {
  return model == nullptr ? EINVAL
                          : model->model.readRegister(kind, index, out);
}
RV_SIM_EXPORT int rv_sim_read_memory(rv_sim_model_t *model, uint64_t addr,
                                     void *buffer, size_t size) {
  return model == nullptr ? EINVAL
                          : model->model.readMemory(addr, buffer, size);
}
RV_SIM_EXPORT void rv_sim_destroy(rv_sim_model_t *model) {
  if (model == nullptr) return;
  model->model.dumpPerformanceCounters();
  delete model;
}
RV_SIM_EXPORT int rv_sim_query_model(rv_sim_model_info_t *out) {
  if (out == nullptr)
    return EINVAL;
  // 先整体清零，为 ABI 结构未来新增字段提供确定的默认值。
  *out = {};
  out->abi_version = RV_SIM_ABI_VERSION;
  out->platform_id = CONFIG_PLATFORM_ID;
  out->xlen = CONFIG_XLEN;
  out->gpr_count = CONFIG_GPR_COUNT;
  out->supported_roles = RV_SIM_SUPPORT_DUT;
  return 0;
}

} // extern "C"
