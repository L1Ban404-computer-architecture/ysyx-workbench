#include "backend.hpp"

#include <cerrno>
#include <new>
#include <string>

#include "Vtop.h"
#include <verilated.h>

#include "board/nvboard.hpp"
#include "probe.hpp"

#if defined(YSYX_SOC_WAVE)
#include <verilated_fst_c.h>
#endif

namespace {

// DPI 函数没有 DUT 参数。仅在 Vtop::eval() 期间把当前实例 Flash 绑定到
// 线程局部视图，使多个实例和同线程交错执行都不会串用镜像。
thread_local std::span<const std::uint8_t> active_flash;

class DpiBinding {
public:
  explicit DpiBinding(std::span<const std::uint8_t> flash) noexcept
      : previous_(active_flash) {
    active_flash = flash;
  }
  ~DpiBinding() { active_flash = previous_; }

private:
  std::span<const std::uint8_t> previous_;
};

} // namespace

extern "C" void flash_read(int address, int *data) {
  if (data == nullptr) return;

  // Flash DPI 以小端序读一个字，镜像尾部不足一个字时用零补齐。
  std::uint32_t value = 0;
  const auto offset = static_cast<std::size_t>(address);
  if (address >= 0 && offset < active_flash.size()) {
    const auto remaining = active_flash.size() - offset;
    for (std::size_t i = 0; i < sizeof(value) && i < remaining; ++i) {
      value |= static_cast<std::uint32_t>(active_flash[offset + i]) << (8u * i);
    }
  }
  *data = static_cast<int>(value);
}

extern "C" void mrom_read(int, int *data) {
  if (data != nullptr)
    *data = 0;
}

namespace ysyx_soc {

struct VerilatorBackend::Impl {
  std::unique_ptr<VerilatedContext> context;
  std::unique_ptr<Vtop> top;
#if defined(YSYX_SOC_WAVE)
  std::unique_ptr<VerilatedFstC> waveform;
#endif
  NvboardFrontend nvboard;

  void eval(std::span<const std::uint8_t> flash) noexcept {
    DpiBinding binding(flash);
    top->eval();
  }

  void dump() noexcept {
#if defined(YSYX_SOC_WAVE)
    if (waveform)
      waveform->dump(context->time());
#endif
  }

  void cycle(std::span<const std::uint8_t> flash,
             bool update_nvboard) noexcept {
    // 每次 tick 先驱动板级输入，再分别求值并记录两个时钟边沿。
    if (update_nvboard)
      nvboard.update();
    top->clock = 0;
    eval(flash);
    dump();
    context->timeInc(1);
    top->clock = 1;
    eval(flash);
    dump();
    context->timeInc(1);
  }

  void finish(std::span<const std::uint8_t> flash) noexcept {
    top->clock = 0;
    eval(flash);
    dump();
    context->timeInc(1);
  }

  void reset(std::span<const std::uint8_t> flash) noexcept {
    top->clock = 0;
    top->reset = 1;
    eval(flash);
    for (int i = 0; i < 5; ++i)
      cycle(flash, false);
    top->reset = 0;
    eval(flash);
    dump();
    context->timeInc(1);
  }

  ~Impl() {
    // NVBoard 引脚直接引用 Vtop 端口，必须先于 Vtop final 停止。
    nvboard.stop();
#if defined(YSYX_SOC_WAVE)
    if (waveform)
      waveform->close();
#endif
    if (top)
      top->final();
  }
};

VerilatorBackend::VerilatorBackend() = default;
VerilatorBackend::~VerilatorBackend() = default;

int VerilatorBackend::initialize(const char *output_prefix,
                                 std::span<const std::uint8_t> flash) noexcept {
  if (output_prefix == nullptr || impl_ != nullptr)
    return EINVAL;
  try {
    auto impl = std::make_unique<Impl>();
    int rc = impl->nvboard.reserve();
    if (rc != 0)
      return rc;

    impl->context = std::make_unique<VerilatedContext>();
    impl->top = std::make_unique<Vtop>(impl->context.get());
#if defined(YSYX_SOC_WAVE)
    impl->context->traceEverOn(true);
    impl->waveform = std::make_unique<VerilatedFstC>();
    impl->top->trace(impl->waveform.get(), 99);
    const std::string path = std::string(output_prefix) + "-wave.fst";
    impl->waveform->open(path.c_str());
#else
    (void)output_prefix;
#endif

    // 首次复位不更新 NVBoard；复位完成后才暴露 Vtop 板级端口。
    impl->reset(flash);
    rc = impl->nvboard.start(*impl->top);
    if (rc != 0)
      return rc;

    impl_ = std::move(impl);
    return 0;
  } catch (const std::bad_alloc &) {
    return ENOMEM;
  } catch (...) {
    return EIO;
  }
}

void VerilatorBackend::reset(std::span<const std::uint8_t> flash) noexcept {
  impl_->reset(flash);
}

void VerilatorBackend::tick(std::span<const std::uint8_t> flash) noexcept {
  impl_->cycle(flash, true);
}

void VerilatorBackend::finish(std::span<const std::uint8_t> flash) noexcept {
  if (impl_ != nullptr)
    impl_->finish(flash);
}

bool VerilatorBackend::quitRequested() const noexcept {
  return impl_ != nullptr && impl_->nvboard.quitRequested();
}

bool VerilatorBackend::sampleRetire(RetireEvent *out) const noexcept {
  return impl_ != nullptr && rtl_probe::sampleRetire(*impl_->top, out);
}

bool VerilatorBackend::samplePerformanceCounters(
    PerformanceCounters *out) const noexcept {
  return impl_ != nullptr &&
         rtl_probe::samplePerformanceCounters(*impl_->top, out);
}

} // namespace ysyx_soc
