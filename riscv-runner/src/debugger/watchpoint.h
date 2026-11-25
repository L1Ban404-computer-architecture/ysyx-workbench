#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "expression.h"

class DebugAccess;

// 供调试器显示的观察点快照，baseline 为最近一次成功求值的结果。
struct WatchpointInfo {
  uint64_t id = 0;
  std::string expression;
  uint32_t baseline = 0;
};

// 一次检查中的值变化或求值错误，两类事件都会暂停 SDB 执行。
struct WatchpointEvent {
  enum class Kind { kChanged, kError };

  Kind kind = Kind::kChanged;
  uint64_t id = 0;
  std::string expression;
  uint32_t old_value = 0;
  uint32_t new_value = 0;
  std::string error;
};

// 创建观察点的结果。成功时包含初始基线和动态依赖标志。
struct WatchpointCreateResult {
  bool ok = false;
  WatchpointInfo watchpoint;
  bool has_dynamic_dependency = false;
  std::string error;
};

// 持有已编译的表达式，按退休边界检测结果变化。
class WatchpointManager {
public:
  // 编译并求值成功后登记观察点，使用当前值建立初始基线。
  WatchpointCreateResult Add(const std::string &source, DebugAccess &access);
  // 删除指定编号，返回该观察点是否存在。
  bool Remove(uint64_t id);
  std::vector<WatchpointInfo> List() const;
  // 检查所有观察点，记录变化和错误。求值失败时保留原基线。
  std::vector<WatchpointEvent> Check(DebugAccess &access);
  bool empty() const;

private:
  struct Watchpoint {
    uint64_t id = 0;
    std::unique_ptr<Expression> expression;
    uint32_t baseline = 0;
  };

  uint64_t next_id_ = 1;
  std::vector<Watchpoint> watchpoints_;
};
