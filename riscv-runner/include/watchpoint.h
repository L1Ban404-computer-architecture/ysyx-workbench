#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "expression.h"

class DebugAccess;

struct WatchpointInfo {
  uint64_t id = 0;
  std::string expression;
  uint32_t baseline = 0;
};

struct WatchpointEvent {
  enum class Kind { kChanged, kError };

  Kind kind = Kind::kChanged;
  uint64_t id = 0;
  std::string expression;
  uint32_t old_value = 0;
  uint32_t new_value = 0;
  std::string error;
};

struct WatchpointCreateResult {
  bool ok = false;
  WatchpointInfo watchpoint;
  bool has_dynamic_dependency = false;
  std::string error;
};

/** @brief 管理以表达式结果变化为触发条件的持久观察点。 */
class WatchpointManager {
 public:
  WatchpointCreateResult Add(const std::string &source, DebugAccess &access);
  bool Remove(uint64_t id);
  std::vector<WatchpointInfo> List() const;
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
