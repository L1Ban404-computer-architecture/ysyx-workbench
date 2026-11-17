#pragma once

#include <cstdint>
#include <memory>

#include "bus/core_bus.hpp"
#include "rtl/get_signals.hpp"

namespace mini_soc::rtl {

/// Verilator 顶层、仿真时间、可选波形和 DPI 地址空间绑定的 RAII 包装。
///
/// 通过 PImpl 隔离所有 Verilator 生成类型，使 core/
/// 及更低层无需包含相关头文件。
class Harness {
public:
  Harness();
  Harness(const Harness &) = delete;
  Harness &operator=(const Harness &) = delete;
  ~Harness();

  /// 创建 RTL 实例并按编译选项打开 FST；每个对象只能调用一次。
  int initialize(const char *output_prefix) noexcept;
  /// 保持低有效复位至少五个完整 tick；顶层存储模型同步清除响应队列。
  void reset(bus::TargetRef) noexcept;
  /// 推进一个完整时钟周期；求值期间的 DPI 请求直接访问给定目标。
  void tick(bus::TargetRef) noexcept;
  /// 若当前周期有退休事件则复制全部调试信号；否则返回 false。
  bool sampleRetire(RetireSignals *) const noexcept;
  /// 无副作用读取当前 RTL 私有性能计数器。
  bool samplePerformanceCounters(PerformanceCounters *) const noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace mini_soc::rtl
