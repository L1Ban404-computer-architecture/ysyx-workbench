#include "rtl/harness.hpp"

#include <cerrno>
#include <new>
#include <string>

#include "Vtop.h"
#include "rtl/dpi_memory.hpp"
#include "config/platform.h"
#include <verilated.h>

#if defined(MINI_SOC_WAVE)
#include <verilated_fst_c.h>
#endif

namespace mini_soc::rtl {

struct Harness::Impl {
  // context 必须比 top 和 waveform 后析构，因此声明在它们之前。
  std::unique_ptr<VerilatedContext> context;
  std::unique_ptr<Vtop> top;
#if defined(MINI_SOC_WAVE)
  std::unique_ptr<VerilatedFstC> waveform;
#endif
  void eval(bus::TargetRef target) noexcept {
    DpiTargetScope scope(target);
    top->eval();
  }
  void dump() noexcept {
#if defined(MINI_SOC_WAVE)
    if (waveform)
      waveform->dump(context->time());
#endif
  }
  ~Impl() {
#if defined(MINI_SOC_WAVE)
    if (waveform)
      waveform->close();
#endif
  }
};

Harness::Harness() = default;
Harness::~Harness() = default;

int Harness::initialize(const char *output_prefix) noexcept {
  if (output_prefix == nullptr || impl_ != nullptr)
    return EINVAL;
  try {
    auto impl = std::make_unique<Impl>();
    impl->context = std::make_unique<VerilatedContext>();
    impl->top = std::make_unique<Vtop>(impl->context.get());
    impl->top->boot_pc_i = CONFIG_RESET_VECTOR;
#if defined(MINI_SOC_WAVE)
    // traceEverOn 必须在模型开始求值前设置；跟踪深度 99 覆盖完整核心层次。
    Verilated::traceEverOn(true);
    impl->waveform = std::make_unique<VerilatedFstC>();
    impl->top->trace(impl->waveform.get(), 99);
    const std::string path = std::string(output_prefix) + "-wave.fst";
    impl->waveform->open(path.c_str());
#else
    (void)output_prefix;
#endif
    impl_ = std::move(impl);
    return 0;
  } catch (const std::bad_alloc &) {
    return ENOMEM;
  } catch (...) {
    return EIO;
  }
}

void Harness::tick(bus::TargetRef target) noexcept {
  auto &impl = *impl_;
  // 低电平、上升沿和回落阶段都绑定同一地址空间；DPI 请求只会在 RTL
  // 存储模型接受 CoreBus 请求时提交一次。
  impl.top->clk_i = 0;
  impl.eval(target);
  impl.dump();
  impl.context->timeInc(1);
  impl.top->clk_i = 1;
  impl.eval(target);
  impl.dump();
  impl.context->timeInc(1);
  impl.top->clk_i = 0;
  impl.eval(target);
  impl.dump();
  impl.context->timeInc(1);
}

void Harness::reset(bus::TargetRef target) noexcept {
  auto &impl = *impl_;
  impl.top->clk_i = 0;
  impl.top->rst_ni = 0;
  impl.eval(target);
  for (int i = 0; i < 5; ++i)
    tick(target);
  impl.top->rst_ni = 1;
  impl.eval(target);
  impl.dump();
  impl.context->timeInc(1);
}

bool Harness::sampleRetire(RetireSignals *out) const noexcept {
  return out != nullptr && readRetireSignals(*impl_->top, *out);
}

bool Harness::samplePerformanceCounters(PerformanceCounters *out) const noexcept {
  return out != nullptr && impl_ != nullptr &&
         readPerformanceCounters(*impl_->top, *out);
}

} // namespace mini_soc::rtl
