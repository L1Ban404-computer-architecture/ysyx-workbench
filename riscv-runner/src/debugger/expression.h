#pragma once

#include <cstdint>
#include <memory>
#include <string>

class DebugAccess;
class ExpressionParser;

// 求值结果。ok 为 true 时读取 value，否则读取 error。
struct ExpressionResult {
  bool ok = false;
  uint32_t value = 0;
  std::string error;
};

// 一次编译、可重复求值的 RV32 调试表达式。
// 使用 $pc 和 $xN 读取寄存器，使用 mem8、mem16、mem32 或前缀 * 读取内存。
class Expression {
public:
  Expression(Expression &&) noexcept;
  Expression &operator=(Expression &&) noexcept;
  ~Expression();

  Expression(const Expression &) = delete;
  Expression &operator=(const Expression &) = delete;

  // 将表达式编译为语法树。失败时返回空指针，并将诊断写入 error。
  static std::unique_ptr<Expression> Compile(const std::string &source,
                                             std::string *error);

  // 使用当前 DUT 状态求值，结果按无符号 32 位解释。
  ExpressionResult Evaluate(DebugAccess &access) const;
  const std::string &source() const;
  // 语法树包含寄存器或内存读取时返回 true。
  bool has_dynamic_dependency() const;

private:
  struct Node;
  friend class ExpressionParser;

  Expression(std::string source, std::unique_ptr<Node> root,
             bool has_dynamic_dependency);

  std::string source_;
  std::unique_ptr<Node> root_;
  bool has_dynamic_dependency_ = false;
};
