#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include <riscv_sim_api.h>

#include "core/retire_trace.hpp"
#include "device/device_manager.hpp"
#include "memory/storage.hpp"
#include "rtl/harness.hpp"
#include "utils/logger.hpp"

namespace mini_soc::core {

/// 单个 DUT 实例的组合根与生命周期协调器。
///
/// 成员声明顺序体现依赖关系：日志和地址空间先存在，存储/设备向地址空间注册，
/// Harness 最后通过 TargetRef 访问它。Model 不可安全移动或复制，因为映射中保存了
/// 成员子对象地址；外层 rv_sim_model 也始终以固定堆地址持有它。
class Model {
public:
  /// 建立日志、地址图、设备和 Verilator 模型。每个实例只能初始化一次。
  int initialize(const rv_sim_runtime_config_t &) noexcept;
  /// 装载裸镜像；不隐式复位 CPU，调用顺序由 runner 控制。
  int loadImage(const void *, std::size_t) noexcept;
  /// 复位设备、总线/RTL 和影子架构状态，保留已加载的内存内容。
  void reset() noexcept;
  /// 推进时钟直到恰好一条指令退休，并产出 runner trace。
  int execute(rv_sim_retire_trace_t *) noexcept;
  /// 从退休提交维护的影子状态读取 PC/GPR。
  int readRegister(rv_sim_reg_kind_t, std::uint32_t,
                   std::uint64_t *) const noexcept;
  /// 无副作用读取普通存储，MMIO 不可通过此接口访问。
  int readMemory(std::uint64_t, void *, std::size_t) const noexcept;
  /// 在 RTL 释放前将私有性能计数器输出到终端和独立日志。
  void dumpPerformanceCounters() const noexcept;

private:
  utils::Logger logger_;
  memory::AddressSpace address_space_;
  memory::Storage storage_;
  device::DeviceManager devices_;
  rtl::Harness harness_;
  ShadowState shadow_;
  std::string performance_path_;
  bool initialized_ = false;
  bool execution_started_ = false;
  bool quit_pending_ = false;
};

} // namespace mini_soc::core
