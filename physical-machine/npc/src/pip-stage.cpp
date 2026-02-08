#include "common/debug.h"
#include <common.h>
#include <pip-stage.h>

PipStage::PipStage()
    : cyclesbegin(0), pc(0), inst(0), ifcost(0), lscost(0), idcost(0),
      excost(0), wbcost(0), inst_type(InstType::Other), endflag(false),
      log_open_(false) {}

void PipStage::openLog(const std::string &path) {
  if (log_file_.is_open()) {
    log_file_.close();
  }
  log_file_.open(path, std::ios::out | std::ios::trunc);
  log_open_ = log_file_.is_open();
  Log("PipStage log opened: %s (status: %s)", path.c_str(),
      log_open_ ? "success" : "failed");
}

void PipStage::updateLog() {
  Assert(log_open_, "Log file is not open");
  log_file_ << "PIP_STAGE_LOG_PLACEHOLDER\n";
  log_file_.flush();
}

void PipStage::closeLog() {
  if (log_file_.is_open()) {
    log_file_.close();
  }
  log_open_ = false;
}

PipStage::InstType PipStage::decodeInstType(uint32_t inst) {
  uint32_t opcode = inst & 0x7f;

  switch (opcode) {
  case 0x03: // LOAD
    return InstType::Load;
  case 0x23: // STORE
    return InstType::Store;
  case 0x63: // BRANCH
    return InstType::Branch;
  case 0x6f: // JAL
  case 0x67: // JALR
    return InstType::Jump;
  case 0x13: // OP-IMM
  case 0x33: // OP
  case 0x37: // LUI
  case 0x17: // AUIPC
    return InstType::Compute;
  default:
    return InstType::Other;
  }
}
