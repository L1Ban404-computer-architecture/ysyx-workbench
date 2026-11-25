#include <cerrno>
#include <new>

#include <riscv_sim_api.h>
#include "model/platform.h"

#include "model/contract.hpp"
#include "model/model.hpp"

// riscv_sim_api.h 只前置声明 rv_sim_model_t。这里给不透明句柄提供唯一实现，
// 使每个 ABI 句柄独占一个 Model，销毁句柄即可按 RAII 顺序释放完整 RTL。
struct rv_sim_model {
  ysyx_soc::Model model;
};

// 全局编译选项默认隐藏符号；只有 runner ABI 入口显式恢复默认可见性。
// 链接阶段还会由 runner_api.map 再做一次白名单约束。
#define RV_SIM_EXPORT __attribute__((visibility("default")))

extern "C" {

/** 创建 DUT 实例，并将所有失败路径规范化为 errno 风格返回值。 */
RV_SIM_EXPORT int rv_sim_create(const rv_sim_runtime_config_t *config,
                                rv_sim_model_t **out) {
  if (config == nullptr || out == nullptr) return EINVAL;
  // 先清空输出，保证调用者不会在失败后误用原有或未初始化指针。
  *out = nullptr;
  auto *handle = new (std::nothrow) rv_sim_model();
  if (handle == nullptr) return ENOMEM;
  const int rc = handle->model.initialize(*config);
  if (rc != 0) {
    delete handle;
    return rc;
  }
  *out = handle;
  return 0;
}

/** 替换实例对应的 Flash 镜像；不会隐式复位 DUT。 */
RV_SIM_EXPORT int rv_sim_load_image(rv_sim_model_t *model, const void *image,
                                    size_t size) {
  return model == nullptr ? EINVAL : model->model.loadImage(image, size);
}

/** 对已经加载的镜像执行一次确定的硬件复位。 */
RV_SIM_EXPORT int rv_sim_reset(rv_sim_model_t *model) {
  if (model == nullptr) return EINVAL;
  model->model.reset();
  return 0;
}

/** 推进到恰好一条指令退休，并填充完整的退休记录。 */
RV_SIM_EXPORT int rv_sim_execute_instruction(rv_sim_model_t *model,
                                             rv_sim_retire_trace_t *out_retire) {
  return model == nullptr ? EINVAL : model->model.execute(out_retire);
}

/**
 * 通过退休记录回放指令行为是 REF 模型的职责。本库只实现 RTL DUT，因此有效参数
 * 返回 ENOSYS；参数错误仍优先返回 EINVAL，便于 runner 诊断调用错误。
 */
RV_SIM_EXPORT int rv_sim_execute_behavior(
    rv_sim_model_t *model, const rv_sim_retire_trace_t *retire) {
  if (model == nullptr || retire == nullptr) return EINVAL;
  return ENOSYS;
}

/** 读取退休边界上的 PC/GPR 影子状态。 */
RV_SIM_EXPORT int rv_sim_read_register(rv_sim_model_t *model,
                                       rv_sim_reg_kind_t kind,
                                       uint32_t index, uint64_t *out) {
  return model == nullptr ? EINVAL
                          : model->model.readRegister(kind, index, out);
}

/** 保留 ABI 入口，但不绕过 RTL 提供宿主侧内存读取。 */
RV_SIM_EXPORT int rv_sim_read_memory(rv_sim_model_t *model, uint64_t address,
                                     void *buffer, size_t size) {
  return model == nullptr ? EINVAL
                          : model->model.readMemory(address, buffer, size);
}

/** 释放 RTL 前输出 model 私有性能计数器。 */
RV_SIM_EXPORT void rv_sim_destroy(rv_sim_model_t *model) {
  if (model == nullptr)
    return;
  model->model.dumpPerformanceCounters();
  delete model;
}

/**
 * 返回编译时契约标识。contract.hpp 的静态断言确保该 platform_id 与实际
 * 编入动态库的 ysyxSoC 地址图完全一致。
 */
RV_SIM_EXPORT int rv_sim_query_model(rv_sim_model_info_t *out) {
  if (out == nullptr) return EINVAL;
  *out = {};
  out->abi_version = RV_SIM_ABI_VERSION;
  out->platform_id = CONFIG_PLATFORM_ID;
  out->xlen = CONFIG_XLEN;
  out->gpr_count = CONFIG_GPR_COUNT;
  out->supported_roles = RV_SIM_SUPPORT_DUT;
  return 0;
}

}  // extern "C"
