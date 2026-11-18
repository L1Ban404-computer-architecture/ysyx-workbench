#pragma once

#include <cstddef>
#include <cstdint>

#include <riscv_sim_api.h>

#include "device/device_manager.hpp"
#include "isa/riscv32/executor.hpp"
#include "memory/storage.hpp"
#include "utils/logger.hpp"

namespace nemu {

/// 单个模拟器实例的组合根。
///
/// Model 拥有 CPU、地址空间、存储、设备、日志和执行器的完整生命周期，实例间
/// 不共享可变状态。一个句柄只能由一个线程调用；不同 Model 可以在不同线程并行。
class Model {
 public:
  /// 根据运行期配置建立日志、存储映射和设备映射，并将 CPU/设备复位。
  /// 返回 0 表示成功，否则返回 errno 风格错误码。失败时成员析构负责回滚资源。
  int initialize(const rv_sim_runtime_config_t &config) noexcept;
  /// 清空全部普通存储并将镜像复制到契约指定地址；不会隐式复位 CPU 或设备。
  int loadImage(const void *image, std::size_t size) noexcept;
  /// 复位 CPU 和设备寄存器。按照 ABI 契约，普通存储内容保持不变。
  void reset() noexcept;
  /// 执行并退休一条指令，将完整行为写入 trace。
  int execute(rv_sim_retire_trace_t *trace) noexcept;
  /// 原子回放一条已退休行为：完整验证成功后才提交寄存器、CSR、PC 和内存修改。
  int apply(const rv_sim_retire_trace_t &trace) noexcept;
  /// 读取调试寄存器。仅支持 ABI 定义的 PC 和有效 GPR 索引。
  int readRegister(rv_sim_reg_kind_t kind, std::uint32_t index,
                   std::uint64_t *out) const noexcept;
  /// 从普通存储读取连续字节；MMIO 不允许通过调试接口产生设备副作用。
  int readMemory(std::uint64_t addr, void *buffer,
                 std::size_t size) const noexcept;
 private:
  // 所有子模块均按值持有；Executor 无额外状态，设备仅在运行期保存 Logger 非拥有指针。
  riscv32::Cpu cpu_;
  memory::AddressSpace address_space_;
  memory::Storage storage_;
  device::DeviceManager devices_;
  util::Logger logger_;
  riscv32::Executor executor_;
  // 退休事务编号属于 model 执行状态；reset 后首条成功退休指令编号为 1。
  std::uint64_t instid_ = 0;
  // 宿主关闭请求在下一次执行入口以 ECANCELED 发布，保证当前退休 trace 完整。
  bool quit_pending_ = false;
};

}  // namespace nemu
