#pragma once

#include "bus/core_bus.hpp"

namespace mini_soc::rtl {

/// 在当前线程的一次 Verilator 求值期间，为 DPI-C 访存函数绑定地址空间。
///
/// DPI import 是进程级 C 符号，无法直接携带 Model 指针。线程局部、可嵌套的
/// 作用域绑定既允许不同句柄在不同线程并行运行，也不会在求值结束后留下悬空引用。
class DpiTargetScope {
public:
  explicit DpiTargetScope(bus::TargetRef target) noexcept;
  DpiTargetScope(const DpiTargetScope &) = delete;
  DpiTargetScope &operator=(const DpiTargetScope &) = delete;
  ~DpiTargetScope();

private:
  bus::TargetRef previous_{};
};

} // namespace mini_soc::rtl
