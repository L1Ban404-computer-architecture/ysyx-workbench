#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "riscv_sim_api.h"

// 为调试命令和轨迹采集提供当前模型状态的只读访问。
// 读取成功时返回 0，模型缺少内存读取接口时返回 ENOSYS。
class DebugAccess {
public:
  virtual ~DebugAccess() = default;

  virtual int ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                           uint64_t *out) = 0;
  virtual int ReadMemory(uint64_t addr, void *buf, size_t size) = 0;
};

// 持有动态库及其模型实例，析构时先销毁实例再卸载动态库。
class LoadedModel : public DebugAccess {
public:
  // 加载动态库并创建实例，装载镜像后复位。
  LoadedModel(const std::string &path, rv_sim_role_t role,
              const std::string &output_path_prefix,
              const std::vector<uint8_t> &image);
  LoadedModel(const LoadedModel &) = delete;
  LoadedModel &operator=(const LoadedModel &) = delete;
  ~LoadedModel() override;

  // 推进已就绪的实例，返回模型的 ABI 状态码。成功时 out_retire 保存退休记录。
  int ExecuteInstruction(rv_sim_retire_trace_t *out_retire);

  // 将 DUT 的退休行为同步给已就绪的参考实例，返回模型的 ABI 状态码。
  int ExecuteBehavior(const rv_sim_retire_trace_t *retire);

  // 读取模型寄存器，返回模型的 ABI 状态码。
  int ReadRegister(rv_sim_reg_kind_t kind, uint32_t index,
                   uint64_t *out) override;

  // 通过可选调试 ABI 读取内存；未实现时返回 ENOSYS。
  int ReadMemory(uint64_t addr, void *buf, size_t size) override;

  // 返回动态库路径，用于诊断输出。
  const std::string &path() const;

private:
  struct ModelApi {
    decltype(&rv_sim_create_with_image) create_with_image = nullptr;
    decltype(&rv_sim_execute_instruction) execute_instruction = nullptr;
    decltype(&rv_sim_execute_behavior) execute_behavior = nullptr;
    decltype(&rv_sim_read_register) read_register = nullptr;
    decltype(&rv_sim_read_memory) read_memory = nullptr;
    decltype(&rv_sim_destroy) destroy = nullptr;
  };

  std::string path_;
  void *handle_;
  rv_sim_model_t *model_;
  ModelApi api_;
};

// 返回有效内存数据位的掩码，访问宽度非法时返回 0。
constexpr uint32_t RetireMemoryDataMask(uint8_t size) {
  switch (size) {
  case 1:
    return UINT8_MAX;
  case 2:
    return UINT16_MAX;
  case 4:
    return UINT32_MAX;
  default:
    return 0;
  }
}
