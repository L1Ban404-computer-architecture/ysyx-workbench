#include "watchpoint.h"

#include <algorithm>
#include <utility>

WatchpointCreateResult WatchpointManager::Add(const std::string &source,
                                              DebugAccess &access) {
  WatchpointCreateResult result;
  std::unique_ptr<Expression> expression =
      Expression::Compile(source, &result.error);
  if (expression == nullptr)
    return result;
  const ExpressionResult initial = expression->Evaluate(access);
  if (!initial.ok) {
    result.error = initial.error;
    return result;
  }
  Watchpoint watchpoint;
  watchpoint.id = next_id_++;
  watchpoint.baseline = initial.value;
  result.watchpoint = {watchpoint.id, source, initial.value};
  result.has_dynamic_dependency = expression->has_dynamic_dependency();
  watchpoint.expression = std::move(expression);
  watchpoints_.push_back(std::move(watchpoint));
  result.ok = true;
  return result;
}

bool WatchpointManager::Remove(uint64_t id) {
  const auto found = std::find_if(
      watchpoints_.begin(), watchpoints_.end(),
      [id](const Watchpoint &watchpoint) { return watchpoint.id == id; });
  if (found == watchpoints_.end())
    return false;
  watchpoints_.erase(found);
  return true;
}

std::vector<WatchpointInfo> WatchpointManager::List() const {
  std::vector<WatchpointInfo> result;
  result.reserve(watchpoints_.size());
  for (const Watchpoint &watchpoint : watchpoints_) {
    result.push_back(
        {watchpoint.id, watchpoint.expression->source(), watchpoint.baseline});
  }
  return result;
}

std::vector<WatchpointEvent> WatchpointManager::Check(DebugAccess &access) {
  std::vector<WatchpointEvent> events;
  for (Watchpoint &watchpoint : watchpoints_) {
    const ExpressionResult current = watchpoint.expression->Evaluate(access);
    if (!current.ok) {
      events.push_back({WatchpointEvent::Kind::kError, watchpoint.id,
                        watchpoint.expression->source(), watchpoint.baseline, 0,
                        current.error});
      continue;
    }
    if (current.value == watchpoint.baseline)
      continue;
    // 暂停前更新基线，继续运行时从本次命中的值开始比较。
    const uint32_t previous = watchpoint.baseline;
    watchpoint.baseline = current.value;
    events.push_back({WatchpointEvent::Kind::kChanged, watchpoint.id,
                      watchpoint.expression->source(), previous, current.value,
                      ""});
  }
  return events;
}

bool WatchpointManager::empty() const { return watchpoints_.empty(); }
