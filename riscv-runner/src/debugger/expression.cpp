#include "expression.h"

#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <utility>

#include "model.h"

namespace {

enum class TokenKind {
  kEnd,
  kNumber,
  kRegister,
  kIdentifier,
  kLParen,
  kRParen,
  kComma,
  kOperator,
  kInvalid
};

struct Token {
  TokenKind kind = TokenKind::kInvalid;
  std::string text;
  uint32_t number = 0;
  size_t offset = 0; // 源字符串中的字节偏移，用于定位语法错误
};

// 词法分析保留原始拼写，便于报错和区分复合运算符。
class Lexer {
public:
  explicit Lexer(const std::string &source) : source_(source) {}

  Token Next() {
    while (offset_ < source_.size() &&
           std::isspace(static_cast<unsigned char>(source_[offset_]))) {
      ++offset_;
    }
    if (offset_ == source_.size())
      return {TokenKind::kEnd, "", 0, offset_};

    const size_t begin = offset_;
    const char ch = source_[offset_];
    if (std::isdigit(static_cast<unsigned char>(ch)))
      return Number();
    if (ch == '$')
      return Register();
    if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
      return Identifier();
    }
    ++offset_;
    if (ch == '(')
      return {TokenKind::kLParen, "(", 0, begin};
    if (ch == ')')
      return {TokenKind::kRParen, ")", 0, begin};
    if (ch == ',')
      return {TokenKind::kComma, ",", 0, begin};

    // 先匹配双字符运算符，确保 <=、<< 等作为一个词法单元。
    std::string op(1, ch);
    if (offset_ < source_.size()) {
      const std::string two = source_.substr(begin, 2);
      if (two == "&&" || two == "||" || two == "==" || two == "!=" ||
          two == "<=" || two == ">=" || two == "<<" || two == ">>") {
        ++offset_;
        op = two;
      }
    }
    if (std::strchr("+-*/%!~<>=&^|", ch) != nullptr) {
      return {TokenKind::kOperator, op, 0, begin};
    }
    return {TokenKind::kInvalid, op, 0, begin};
  }

private:
  Token Number() {
    const size_t begin = offset_;
    if (source_[offset_] == '0' && offset_ + 1 < source_.size() &&
        (source_[offset_ + 1] == 'x' || source_[offset_ + 1] == 'X')) {
      offset_ += 2;
      const size_t digits = offset_;
      while (offset_ < source_.size() &&
             std::isxdigit(static_cast<unsigned char>(source_[offset_]))) {
        ++offset_;
      }
      if (offset_ == digits) {
        return {TokenKind::kInvalid, source_.substr(begin, offset_ - begin), 0,
                begin};
      }
    } else {
      while (offset_ < source_.size() &&
             std::isdigit(static_cast<unsigned char>(source_[offset_]))) {
        ++offset_;
      }
    }
    const std::string text = source_.substr(begin, offset_ - begin);
    errno = 0;
    char *end = nullptr;
    const bool hexadecimal =
        text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    // 0x 前缀表示十六进制，其余数字一律按十进制解析。
    const int base = hexadecimal ? 16 : 10;
    const unsigned long long value = std::strtoull(text.c_str(), &end, base);
    if (errno != 0 || end == nullptr || *end != '\0' ||
        value > std::numeric_limits<uint32_t>::max()) {
      return {TokenKind::kInvalid, text, 0, begin};
    }
    return {TokenKind::kNumber, text, static_cast<uint32_t>(value), begin};
  }

  Token Register() {
    const size_t begin = offset_++;
    while (offset_ < source_.size() &&
           std::isalnum(static_cast<unsigned char>(source_[offset_]))) {
      ++offset_;
    }
    return {TokenKind::kRegister, source_.substr(begin, offset_ - begin), 0,
            begin};
  }

  Token Identifier() {
    const size_t begin = offset_++;
    while (offset_ < source_.size() &&
           (std::isalnum(static_cast<unsigned char>(source_[offset_])) ||
            source_[offset_] == '_')) {
      ++offset_;
    }
    return {TokenKind::kIdentifier, source_.substr(begin, offset_ - begin), 0,
            begin};
  }

  const std::string &source_;
  size_t offset_ = 0;
};

enum class NodeKind { kConstant, kRegister, kMemory, kUnary, kBinary };
enum class UnaryOp { kPlus, kMinus, kLogicalNot, kBitNot };
enum class BinaryOp {
  kMultiply,
  kDivide,
  kModulo,
  kAdd,
  kSubtract,
  kShiftLeft,
  kShiftRight,
  kLess,
  kLessEqual,
  kGreater,
  kGreaterEqual,
  kEqual,
  kNotEqual,
  kBitAnd,
  kBitXor,
  kBitOr,
  kLogicalAnd,
  kLogicalOr
};

struct EvalState {
  DebugAccess &access;
  std::string error;
};

std::string AccessError(const char *operation, int rc) {
  return std::string(operation) + " failed: rc=" + std::to_string(rc);
}

} // namespace

// 求值通过 DebugAccess 读取当前状态，语法树可跨多条退休指令复用。
struct Expression::Node {
  NodeKind kind = NodeKind::kConstant;
  uint32_t value = 0;
  rv_sim_reg_kind_t reg_kind = RV_SIM_REG_PC;
  uint32_t reg_index = 0;
  size_t memory_width = 0;
  UnaryOp unary = UnaryOp::kPlus;
  BinaryOp binary = BinaryOp::kAdd;
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;

  bool Evaluate(EvalState *state, uint32_t *out) const {
    switch (kind) {
    case NodeKind::kConstant:
      *out = value;
      return true;
    case NodeKind::kRegister: {
      uint64_t raw = 0;
      const int rc = state->access.ReadRegister(reg_kind, reg_index, &raw);
      if (rc != 0) {
        state->error = rc == ENOSYS ? "model does not support register reads"
                                    : AccessError("register read", rc);
        return false;
      }
      *out = static_cast<uint32_t>(raw);
      return true;
    }
    case NodeKind::kMemory: {
      uint32_t address = 0;
      if (!left->Evaluate(state, &address))
        return false;
      uint8_t bytes[4] = {};
      const int rc = state->access.ReadMemory(address, bytes, memory_width);
      if (rc != 0) {
        state->error = rc == ENOSYS ? "model does not support memory reads"
                                    : AccessError("memory read", rc);
        return false;
      }
      // 按目标的小端字节序组装结果，窄读取零扩展到 32 位。
      uint32_t result = 0;
      for (size_t i = 0; i < memory_width; ++i) {
        result |= static_cast<uint32_t>(bytes[i]) << (i * 8);
      }
      *out = result;
      return true;
    }
    case NodeKind::kUnary: {
      uint32_t operand = 0;
      if (!left->Evaluate(state, &operand))
        return false;
      switch (unary) {
      case UnaryOp::kPlus:
        *out = operand;
        return true;
      case UnaryOp::kMinus:
        *out = uint32_t{0} - operand;
        return true;
      case UnaryOp::kLogicalNot:
        *out = operand == 0 ? 1u : 0u;
        return true;
      case UnaryOp::kBitNot:
        *out = ~operand;
        return true;
      }
      break;
    }
    case NodeKind::kBinary: {
      uint32_t lhs = 0;
      if (!left->Evaluate(state, &lhs))
        return false;
      // 逻辑运算短路时跳过右子树，包括其中的寄存器或内存读取。
      if (binary == BinaryOp::kLogicalAnd && lhs == 0) {
        *out = 0;
        return true;
      }
      if (binary == BinaryOp::kLogicalOr && lhs != 0) {
        *out = 1;
        return true;
      }
      uint32_t rhs = 0;
      if (!right->Evaluate(state, &rhs))
        return false;
      // 算术按 32 位无符号数求值，右移补零，关系比较采用无符号顺序。
      switch (binary) {
      case BinaryOp::kMultiply:
        *out = lhs * rhs;
        return true;
      case BinaryOp::kDivide:
        if (rhs == 0)
          state->error = "division by zero";
        else
          *out = lhs / rhs;
        return rhs != 0;
      case BinaryOp::kModulo:
        if (rhs == 0)
          state->error = "modulo by zero";
        else
          *out = lhs % rhs;
        return rhs != 0;
      case BinaryOp::kAdd:
        *out = lhs + rhs;
        return true;
      case BinaryOp::kSubtract:
        *out = lhs - rhs;
        return true;
      case BinaryOp::kShiftLeft:
      case BinaryOp::kShiftRight:
        if (rhs >= 32) {
          state->error = "shift count must be less than 32";
          return false;
        }
        *out = binary == BinaryOp::kShiftLeft ? lhs << rhs : lhs >> rhs;
        return true;
      case BinaryOp::kLess:
        *out = lhs < rhs;
        return true;
      case BinaryOp::kLessEqual:
        *out = lhs <= rhs;
        return true;
      case BinaryOp::kGreater:
        *out = lhs > rhs;
        return true;
      case BinaryOp::kGreaterEqual:
        *out = lhs >= rhs;
        return true;
      case BinaryOp::kEqual:
        *out = lhs == rhs;
        return true;
      case BinaryOp::kNotEqual:
        *out = lhs != rhs;
        return true;
      case BinaryOp::kBitAnd:
        *out = lhs & rhs;
        return true;
      case BinaryOp::kBitXor:
        *out = lhs ^ rhs;
        return true;
      case BinaryOp::kBitOr:
        *out = lhs | rhs;
        return true;
      case BinaryOp::kLogicalAnd:
        *out = rhs != 0;
        return true;
      case BinaryOp::kLogicalOr:
        *out = rhs != 0;
        return true;
      }
      break;
    }
    }
    state->error = "internal expression error";
    return false;
  }
};

// 单目和基本表达式递归解析，双目运算采用优先级爬升。
class ExpressionParser {
public:
  explicit ExpressionParser(const std::string &source) : lexer_(source) {
    Advance();
  }

  std::unique_ptr<Expression> Parse(const std::string &source,
                                    std::string *error) {
    if (current_.kind == TokenKind::kEnd) {
      *error = "expression is empty";
      return nullptr;
    }
    auto root = ParseBinary(1);
    if (root == nullptr) {
      *error = error_;
      return nullptr;
    }
    if (current_.kind != TokenKind::kEnd) {
      Fail("unexpected token '" + current_.text + "'", current_.offset);
      *error = error_;
      return nullptr;
    }
    return std::unique_ptr<Expression>(
        new Expression(source, std::move(root), dynamic_));
  }

private:
  struct BinarySpec {
    int precedence;
    BinaryOp op;
  };

  static bool Binary(const std::string &text, BinarySpec *out) {
    if (text == "||")
      *out = {1, BinaryOp::kLogicalOr};
    else if (text == "&&")
      *out = {2, BinaryOp::kLogicalAnd};
    else if (text == "|")
      *out = {3, BinaryOp::kBitOr};
    else if (text == "^")
      *out = {4, BinaryOp::kBitXor};
    else if (text == "&")
      *out = {5, BinaryOp::kBitAnd};
    else if (text == "==")
      *out = {6, BinaryOp::kEqual};
    else if (text == "!=")
      *out = {6, BinaryOp::kNotEqual};
    else if (text == "<")
      *out = {7, BinaryOp::kLess};
    else if (text == "<=")
      *out = {7, BinaryOp::kLessEqual};
    else if (text == ">")
      *out = {7, BinaryOp::kGreater};
    else if (text == ">=")
      *out = {7, BinaryOp::kGreaterEqual};
    else if (text == "<<")
      *out = {8, BinaryOp::kShiftLeft};
    else if (text == ">>")
      *out = {8, BinaryOp::kShiftRight};
    else if (text == "+")
      *out = {9, BinaryOp::kAdd};
    else if (text == "-")
      *out = {9, BinaryOp::kSubtract};
    else if (text == "*")
      *out = {10, BinaryOp::kMultiply};
    else if (text == "/")
      *out = {10, BinaryOp::kDivide};
    else if (text == "%")
      *out = {10, BinaryOp::kModulo};
    else
      return false;
    return true;
  }

  std::unique_ptr<Expression::Node> ParseBinary(int minimum) {
    auto left = ParseUnary();
    if (left == nullptr)
      return nullptr;
    while (current_.kind == TokenKind::kOperator) {
      BinarySpec spec = {};
      if (!Binary(current_.text, &spec) || spec.precedence < minimum)
        break;
      Advance();
      // 右侧只吸收更高优先级的运算符，同级运算符因此左结合。
      auto right = ParseBinary(spec.precedence + 1);
      if (right == nullptr)
        return nullptr;
      auto node = std::make_unique<Expression::Node>();
      node->kind = NodeKind::kBinary;
      node->binary = spec.op;
      node->left = std::move(left);
      node->right = std::move(right);
      left = std::move(node);
    }
    return left;
  }

  std::unique_ptr<Expression::Node> ParseUnary() {
    if (current_.kind == TokenKind::kOperator &&
        (current_.text == "+" || current_.text == "-" || current_.text == "!" ||
         current_.text == "~" || current_.text == "*")) {
      const std::string op = current_.text;
      Advance();
      auto operand = ParseUnary();
      if (operand == nullptr)
        return nullptr;
      auto node = std::make_unique<Expression::Node>();
      node->left = std::move(operand);
      if (op == "*") {
        // 前缀 * 等价于 mem32，其操作数按地址求值。
        node->kind = NodeKind::kMemory;
        node->memory_width = 4;
        dynamic_ = true;
      } else {
        node->kind = NodeKind::kUnary;
        if (op == "+")
          node->unary = UnaryOp::kPlus;
        else if (op == "-")
          node->unary = UnaryOp::kMinus;
        else if (op == "!")
          node->unary = UnaryOp::kLogicalNot;
        else
          node->unary = UnaryOp::kBitNot;
      }
      return node;
    }
    return ParsePrimary();
  }

  std::unique_ptr<Expression::Node> ParsePrimary() {
    if (current_.kind == TokenKind::kInvalid) {
      Fail("invalid token '" + current_.text + "'", current_.offset);
      return nullptr;
    }
    if (current_.kind == TokenKind::kNumber) {
      auto node = std::make_unique<Expression::Node>();
      node->kind = NodeKind::kConstant;
      node->value = current_.number;
      Advance();
      return node;
    }
    if (current_.kind == TokenKind::kRegister)
      return ParseRegister();
    if (current_.kind == TokenKind::kIdentifier)
      return ParseMemoryFunction();
    if (current_.kind == TokenKind::kLParen) {
      Advance();
      auto node = ParseBinary(1);
      if (node == nullptr)
        return nullptr;
      if (current_.kind != TokenKind::kRParen) {
        Fail("expected ')'", current_.offset);
        return nullptr;
      }
      Advance();
      return node;
    }
    Fail("expected an operand", current_.offset);
    return nullptr;
  }

  std::unique_ptr<Expression::Node> ParseRegister() {
    const Token token = current_;
    Advance();
    auto node = std::make_unique<Expression::Node>();
    node->kind = NodeKind::kRegister;
    if (token.text == "$pc") {
      node->reg_kind = RV_SIM_REG_PC;
    } else if (token.text.size() >= 3 && token.text[1] == 'x') {
      const std::string digits = token.text.substr(2);
      if (digits.empty() ||
          digits.find_first_not_of("0123456789") != std::string::npos) {
        Fail("invalid register '" + token.text + "'", token.offset);
        return nullptr;
      }
      const unsigned long index = std::strtoul(digits.c_str(), nullptr, 10);
      // 编译时检查 RV32 编号，具体模型的寄存器可用性在求值时检查。
      if (index >= 32u) {
        Fail("register '" + token.text + "' is unavailable for this platform",
             token.offset);
        return nullptr;
      }
      node->reg_kind = RV_SIM_REG_GPR;
      node->reg_index = static_cast<uint32_t>(index);
    } else {
      Fail("unknown register '" + token.text + "'", token.offset);
      return nullptr;
    }
    dynamic_ = true;
    return node;
  }

  std::unique_ptr<Expression::Node> ParseMemoryFunction() {
    const Token function = current_;
    size_t width = 0;
    if (function.text == "mem8")
      width = 1;
    else if (function.text == "mem16")
      width = 2;
    else if (function.text == "mem32")
      width = 4;
    else {
      Fail("unknown function '" + function.text + "'", function.offset);
      return nullptr;
    }
    Advance();
    if (current_.kind != TokenKind::kLParen) {
      Fail("expected '(' after " + function.text, current_.offset);
      return nullptr;
    }
    Advance();
    auto address = ParseBinary(1);
    if (address == nullptr)
      return nullptr;
    if (current_.kind != TokenKind::kRParen) {
      Fail("expected ')' after " + function.text, current_.offset);
      return nullptr;
    }
    Advance();
    auto node = std::make_unique<Expression::Node>();
    node->kind = NodeKind::kMemory;
    node->memory_width = width;
    node->left = std::move(address);
    dynamic_ = true;
    return node;
  }

  void Advance() { current_ = lexer_.Next(); }

  void Fail(const std::string &message, size_t offset) {
    // 保留首个错误，避免外层解析覆盖更具体的位置。
    if (error_.empty()) {
      error_ = message + " at column " + std::to_string(offset + 1);
    }
  }

  Lexer lexer_;
  Token current_;
  std::string error_;
  bool dynamic_ = false;
};

Expression::Expression(std::string source, std::unique_ptr<Node> root,
                       bool has_dynamic_dependency)
    : source_(std::move(source)), root_(std::move(root)),
      has_dynamic_dependency_(has_dynamic_dependency) {}

Expression::Expression(Expression &&) noexcept = default;
Expression &Expression::operator=(Expression &&) noexcept = default;
Expression::~Expression() = default;

std::unique_ptr<Expression> Expression::Compile(const std::string &source,
                                                std::string *error) {
  if (error == nullptr)
    return nullptr;
  error->clear();
  ExpressionParser parser(source);
  return parser.Parse(source, error);
}

ExpressionResult Expression::Evaluate(DebugAccess &access) const {
  EvalState state{access, ""};
  ExpressionResult result;
  result.ok = root_->Evaluate(&state, &result.value);
  result.error = std::move(state.error);
  return result;
}

const std::string &Expression::source() const { return source_; }

bool Expression::has_dynamic_dependency() const {
  return has_dynamic_dependency_;
}
