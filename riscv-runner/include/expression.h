#pragma once

#include <cstdint>
#include <memory>
#include <string>

class DebugAccess;
class ExpressionParser;

struct ExpressionResult {
  bool ok = false;
  uint32_t value = 0;
  std::string error;
};

/** @brief 一次编译、可重复求值的 RV32 调试表达式。 */
class Expression {
 public:
  Expression(Expression &&) noexcept;
  Expression &operator=(Expression &&) noexcept;
  ~Expression();

  Expression(const Expression &) = delete;
  Expression &operator=(const Expression &) = delete;

  static std::unique_ptr<Expression> Compile(const std::string &source,
                                             std::string *error);

  ExpressionResult Evaluate(DebugAccess &access) const;
  const std::string &source() const;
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
