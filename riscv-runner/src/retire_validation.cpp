#include "retire_validation.h"

#include <cstring>
#include <string>

#include "rv_contract.h"

namespace {

bool BooleanField(const char *name, uint8_t value, std::string *error) {
  if (value <= 1) return true;
  *error = std::string(name) + " must be 0 or 1";
  return false;
}

}  // namespace

bool ValidateRetireTrace(const rv_sim_retire_trace_t &trace,
                         std::string *error) {
  if (error == nullptr) return false;
  error->clear();
  if (!BooleanField("gpr_we", trace.gpr_we, error) ||
      !BooleanField("redirect_valid", trace.redirect_valid, error) ||
      !BooleanField("skip_difftest", trace.skip_difftest, error)) {
    return false;
  }
  // 动态模型可能在 enum 存储中写入非法位模式。在验证前以对象表示
  // 读取，避免 C++ 直接对越界 enum 做 lvalue-to-rvalue 转换的 UB。
  uint32_t raw_mem_op = 0;
  std::memcpy(&raw_mem_op, &trace.mem_op, sizeof(raw_mem_op));
  if (raw_mem_op > static_cast<uint32_t>(RV_SIM_MEM_WRITE)) {
    *error = "memory operation is outside the ABI enum";
    return false;
  }
  if (trace.gpr_we != 0 && trace.gpr_waddr >= CONFIG_GPR_COUNT) {
    *error = "GPR write address is outside the configured register file";
    return false;
  }
  if (raw_mem_op != static_cast<uint32_t>(RV_SIM_MEM_NONE) &&
      trace.mem_size != 1 && trace.mem_size != 2 && trace.mem_size != 4) {
    *error = "RV32 memory access width must be 1, 2, or 4 bytes";
    return false;
  }
  return true;
}
