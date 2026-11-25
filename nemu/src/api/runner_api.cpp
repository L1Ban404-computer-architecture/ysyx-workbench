#include "core/model.hpp"

#include <cerrno>
#include <new>

// 不透明句柄仅在 C ABI 实现中可见，每个句柄独占一个模型实例。
struct rv_sim_model {
  nemu::Model model;
};

// 默认隐藏所有 C++ 符号，仅 ABI v15 入口显式导出。
#define RV_SIM_EXPORT __attribute__((visibility("default")))

extern "C" {

// 创建是唯一可能分配句柄并建立完整实例的入口。先将 *out 清空，确保调用者在任何
// 失败路径上都不会得到半初始化句柄。
RV_SIM_EXPORT int rv_sim_create(const rv_sim_runtime_config_t *config,
                                rv_sim_model_t **out) {
  if (config == nullptr || out == nullptr) return EINVAL;
  *out = nullptr;
  auto *model = new (std::nothrow) rv_sim_model();
  if (model == nullptr) return ENOMEM;
  const int rc = model->model.initialize(*config);
  if (rc != 0) {
    delete model;
    return rc;
  }
  *out = model;
  return 0;
}

RV_SIM_EXPORT int rv_sim_load_image(rv_sim_model_t *model, const void *image,
                                    size_t size) {
  if (model == nullptr) return EINVAL;
  return model->model.loadImage(image, size);
}

RV_SIM_EXPORT int rv_sim_reset(rv_sim_model_t *model) {
  if (model == nullptr) return EINVAL;
  model->model.reset();
  return 0;
}

RV_SIM_EXPORT int rv_sim_execute_instruction(rv_sim_model_t *model,
                                             rv_sim_retire_trace_t *out_retire) {
  if (model == nullptr) return EINVAL;
  return model->model.execute(out_retire);
}

RV_SIM_EXPORT int rv_sim_execute_behavior(
    rv_sim_model_t *model, const rv_sim_retire_trace_t *retire) {
  if (model == nullptr || retire == nullptr) return EINVAL;
  return model->model.apply(*retire);
}

RV_SIM_EXPORT int rv_sim_read_register(rv_sim_model_t *model,
                                       rv_sim_reg_kind_t kind,
                                       uint32_t index, uint64_t *out) {
  if (model == nullptr) return EINVAL;
  return model->model.readRegister(kind, index, out);
}

RV_SIM_EXPORT int rv_sim_read_memory(rv_sim_model_t *model, uint64_t addr,
                                     void *buffer, size_t size) {
  if (model == nullptr) return EINVAL;
  return model->model.readMemory(addr, buffer, size);
}

RV_SIM_EXPORT void rv_sim_destroy(rv_sim_model_t *model) { delete model; }

// handshake 不需要实例，runner 必须在解析并调用 create 前先核对 ABI/platform。
RV_SIM_EXPORT int rv_sim_query_model(rv_sim_model_info_t *out) {
  if (out == nullptr) return EINVAL;
  *out = {};
  out->abi_version = RV_SIM_ABI_VERSION;
  out->platform_id = CONFIG_PLATFORM_ID;
  out->xlen = CONFIG_XLEN;
  out->gpr_count = CONFIG_GPR_COUNT;
  out->supported_roles = RV_SIM_SUPPORT_DUT | RV_SIM_SUPPORT_REF;
  return 0;
}

}  // extern "C"
