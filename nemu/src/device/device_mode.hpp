#pragma once

namespace nemu::device {

/// 设备实例的运行方式。ReplayOnly 不建立后端，只提供无状态 MMIO 行为和地址图。
enum class DeviceMode { kFunctional, kReplayOnly };

}  // namespace nemu::device
