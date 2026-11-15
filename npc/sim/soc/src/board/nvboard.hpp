#pragma once

#include <SDL.h>

#include <atomic>

class Vtop;

namespace ysyx_soc {

/** NVBoard 板级前端及其进程级生命周期。 */
class NvboardFrontend {
 public:
  NvboardFrontend() = default;
  NvboardFrontend(const NvboardFrontend &) = delete;
  NvboardFrontend &operator=(const NvboardFrontend &) = delete;
  ~NvboardFrontend();

  /// 预留当前进程的唯一板级实例；启动前失败时由析构自动回滚。
  int reserve() noexcept;
  /// 在 RTL 首次复位后绑定引脚并启动 NVBoard。
  int start(Vtop &) noexcept;
  /// 在一个正常 RTL 周期开始前更新板级输入和界面。
  void update() noexcept;
  /// 查询用户是否请求退出仿真。
  bool quitRequested() const noexcept;
  /// 在 Vtop final/析构前停止 NVBoard；可重复调用。
  void stop() noexcept;

 private:
  static int SDLCALL filterEvent(void *, SDL_Event *);
  void installFilter() noexcept;
  void restoreFilter() noexcept;

  bool reserved_ = false;
  bool committed_ = false;
  bool started_ = false;
  std::atomic<bool> quit_requested_{false};
  SDL_EventFilter previous_filter_ = nullptr;
  void *previous_filter_data_ = nullptr;
  bool filter_installed_ = false;
};

}  // namespace ysyx_soc
