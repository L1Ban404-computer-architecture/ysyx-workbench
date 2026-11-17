#pragma once

#include <cstdint>
#include <memory>
#include <span>

#include "model/rtl_event.hpp"

namespace ysyx_soc {

/**
 * Verilator 执行后端。
 *
 * 封装 Vtop、仿真上下文、DPI Flash、时钟/复位、波形和板级前端。
 * Model 只观察退休事件，不依赖任何 Verilator 生成类型。
 */
class VerilatorBackend {
 public:
  VerilatorBackend();
  VerilatorBackend(const VerilatorBackend &) = delete;
  VerilatorBackend &operator=(const VerilatorBackend &) = delete;
  ~VerilatorBackend();

  /// 创建 Vtop、执行首次 RTL 复位并启动 NVBoard。
  int initialize(const char *output_prefix,
                 std::span<const std::uint8_t> flash) noexcept;
  /// 只复位 RTL；已经启动的 NVBoard 状态保持不变。
  void reset(std::span<const std::uint8_t> flash) noexcept;
  /// 从 NVBoard 更新开始推进一个完整 RTL 周期。
  void tick(std::span<const std::uint8_t> flash) noexcept;
  /// 销毁模型前补齐最后一个下降沿。
  void finish(std::span<const std::uint8_t> flash) noexcept;
  bool quitRequested() const noexcept;
  bool sampleRetire(RetireEvent *) const noexcept;
  bool samplePerformanceCounters(PerformanceCounters *) const noexcept;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace ysyx_soc
