#pragma once

#include "core/model.hpp"

/// C ABI opaque handle 的唯一具体定义。
///
/// 公共头只前置声明 rv_sim_model；将定义限制在 api 模块可防止其他模块绕过 ABI
/// 直接访问 Model。句柄以值方式拥有且只拥有一个模型实例。
struct rv_sim_model {
  nemu::Model model;
};
