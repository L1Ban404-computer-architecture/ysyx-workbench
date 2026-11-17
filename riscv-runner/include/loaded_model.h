#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "debug_access.h"
#include "riscv_sim_api.h"

/** @brief 管理单个动态模型的生命周期。 */
class LoadedModel : public DebugAccess {
 public:
  LoadedModel() = default;
  LoadedModel(const LoadedModel &) = delete;
  LoadedModel &operator=(const LoadedModel &) = delete;
  ~LoadedModel();

  /** @brief 加载模型动态库并解析 C ABI 所需符号。 */
  bool Open(const char *path);

  /** @brief 使用实例配置创建模型、装载镜像并复位到初始状态。 */
  bool Instantiate(const rv_sim_runtime_config_t &config,
                   const std::vector<uint8_t> &image);

  /** @brief 执行一条指令并返回退休轨迹。 */
  int ExecuteInstruction(rv_sim_retire_trace_t *out);

  /** @brief 按给定退休轨迹同步模型行为，用于 skip-difftest。 */
  int ExecuteBehavior(const rv_sim_retire_trace_t *trace);

  /** @brief 通过可选调试 ABI 读取寄存器；未实现时返回 ENOSYS。 */
  int ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                   uint64_t *out) override;

  /** @brief 通过可选调试 ABI 读取内存；未实现时返回 ENOSYS。 */
  int ReadMemory(uint64_t addr, void *buf, size_t size) override;

  /** @brief 查询模型编译时的平台契约信息。 */
  int QueryModel(rv_sim_model_info_t *out);

  /** @brief 返回动态库路径，用于诊断输出。 */
  const std::string &path() const;
  const rv_sim_model_info_t &info() const { return info_; }

 private:
  using CreateFn = int (*)(const rv_sim_runtime_config_t *config,
                           rv_sim_model_t **out);
  using LoadImageFn = int (*)(rv_sim_model_t *model, const void *image,
                              size_t size);
  using ResetFn = int (*)(rv_sim_model_t *model);
  using ExecuteInstructionFn = int (*)(rv_sim_model_t *model,
                                       rv_sim_retire_trace_t *out);
  using ExecuteBehaviorFn = int (*)(rv_sim_model_t *model,
                                    const rv_sim_retire_trace_t *trace);
  using ReadRegisterFn = int (*)(rv_sim_model_t *model,
                                 rv_sim_reg_kind_t kind, uint32_t index,
                                 uint64_t *out);
  using ReadMemoryFn = int (*)(rv_sim_model_t *model, uint64_t addr, void *buf,
                               size_t size);
  using DestroyFn = void (*)(rv_sim_model_t *model);
  using QueryModelFn = int (*)(rv_sim_model_info_t *out);

  struct ModelApi {
    CreateFn create = nullptr;
    LoadImageFn load_image = nullptr;
    ResetFn reset = nullptr;
    ExecuteInstructionFn execute_instruction = nullptr;
    ExecuteBehaviorFn execute_behavior = nullptr;
    ReadRegisterFn read_register = nullptr;
    ReadMemoryFn read_memory = nullptr;
    DestroyFn destroy = nullptr;
    QueryModelFn query_model = nullptr;
  };

  void *ResolveRaw(const char *symbol);
  void *ResolveOptionalRaw(const char *symbol);
  void DestroyInstance();
  void Close();

  std::string path_;
  void *handle_ = nullptr;
  rv_sim_model_t *model_ = nullptr;
  ModelApi api_;
  rv_sim_model_info_t info_ = {};
};

/** @brief 校验模型 ABI、角色、ISA 和 DUT/REF 平台一致性。 */
bool CheckHandshake(LoadedModel &dut, LoadedModel *ref);
