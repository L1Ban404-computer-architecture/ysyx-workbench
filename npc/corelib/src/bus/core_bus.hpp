#pragma once

#include <cstdint>

namespace mini_soc::bus {

/// 一次 CoreBus 访问的完成状态。
///
/// 总线桥只向 RTL 暴露一个 error 位，但 C++ 平台保留细分原因，便于单元测试和
/// 后续诊断。所有失败访问都不得产生部分写入或 MMIO 副作用。
enum class AccessStatus {
  kOk,
  kMisaligned,
  kUnmapped,
  kCrossBoundary,
  kPermissionDenied,
  kDeviceRejected,
};

/// 地址区域的语义类型。MMIO 与普通存储在差分测试和调试读取时必须区别处理。
enum class RegionKind { kMemory, kMmio };

/// 单拍访问宽度，编码与 RTL CoreBus size 及 DPI size 一致。
enum class TransferSize : std::uint8_t {
  kByte = 0,
  kHalf = 1,
  kWord = 2,
};

constexpr unsigned transferBytes(TransferSize size) noexcept {
  const unsigned encoded = static_cast<unsigned>(size);
  return encoded <= static_cast<unsigned>(TransferSize::kWord)
             ? 1u << encoded
             : 0;
}

/// CoreBus 请求的、与具体 Verilator 信号无关的值对象。
struct Request {
  /// true 表示取指；地址空间将额外检查可执行权限并拒绝从 MMIO 取指。
  bool instruction = false;
  /// true 表示写；wstrb 只负责选择写 byte lane。
  bool write = false;
  /// byte/half/word 单拍访问宽度。
  TransferSize size = TransferSize::kWord;
  /// 包含低位偏移的精准 32 位物理地址。
  std::uint32_t addr = 0;
  /// 写数据；读事务中忽略。
  std::uint32_t wdata = 0;
  /// 逐字节写使能，位 0 对应 32 位数据总线的最低 byte lane。
  std::uint8_t wstrb = 0;
};

/// 地址空间完成一次请求后返回给总线桥的结果。
struct Response {
  std::uint32_t rdata = 0;
  AccessStatus status = AccessStatus::kOk;
  RegionKind kind = RegionKind::kMemory;

  bool error() const noexcept { return status != AccessStatus::kOk; }
};

/// 无所有权的类型擦除总线目标。
///
/// 使用函数指针而非 std::function，既避免动态分配，也使调用路径保持 noexcept。
/// context 的生命周期必须覆盖 TargetRef 的全部使用期。
struct TargetRef {
  using AccessFn = Response (*)(void *, const Request &) noexcept;
  void *context = nullptr;
  AccessFn access = nullptr;

  Response operator()(const Request &request) const noexcept {
    // 空目标属于平台接线错误；转换为确定性的总线失败，避免解引用空指针。
    return context == nullptr || access == nullptr
               ? Response{0, AccessStatus::kDeviceRejected}
               : access(context, request);
  }
};

} // namespace mini_soc::bus
