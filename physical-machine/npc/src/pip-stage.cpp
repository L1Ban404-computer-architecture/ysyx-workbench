#include <cstdint>
#include <fstream>
#include <iomanip>
#include <string>

#include <common.h>
#include <pip-stage.h>

PipStage::PipStage()
    : cyclesbegin(0), pc(0), inst(0), ifcost(0), lscost(0), idcost(0),
      excost(0), wbcost(0), inst_type(InstType::Other), endflag(false) {}

void PipStage::openLog(const std::string &path) {
  if (log_file_.is_open()) {
    log_file_.close();
  }
  log_file_.open(path, std::ios::out | std::ios::trunc);
  Assert(log_file_.is_open(), "Log file is not open");
  Log("PipStage log opened: %s", path.c_str());
  log_file_ << "Kanata\t0004\n";
}

void PipStage::updateLog() {
  // Use global instruction counter as instruction ID
  uint64_t insn_id = instcnt;

  // Get stage names based on instruction type
  const char *if_stage = "IF";
  const char *id_stage = "ID";
  const char *ex_stage = "EX";
  const char *ls_stage = "LS";
  const char *wb_stage = "WB";

  // C: Cycle advance (use absolute cycle at start of instruction)
  if (insn_id == 0) {
    log_file_ << "C=\t" << cyclesbegin << "\n";
  }

  // I: Instruction begin
  log_file_ << "I\t" << insn_id << "\t" << pc << "\t0\n";

  // L: Label with PC and instruction encoding
  log_file_ << "L\t" << insn_id << "\t0\t" << std::hex << "0x" << std::setw(8)
            << inst << std::dec << " ";

  // Add instruction type description
  switch (inst_type) {
  case InstType::Load:
    log_file_ << "Load";
    break;
  case InstType::Store:
    log_file_ << "Store";
    break;
  case InstType::Branch:
    log_file_ << "Branch";
    break;
  case InstType::Jump:
    log_file_ << "Jump";
    break;
  case InstType::Compute:
    log_file_ << "Compute";
    break;
  default:
    log_file_ << "Other";
  }
  log_file_ << "\n";
  // S/E: Pipeline stages
  // IF stage
  log_file_ << "S\t" << insn_id << "\t0\t" << if_stage << "\n";
  log_file_ << "C\t" << ifcost << "\n";
  log_file_ << "E\t" << insn_id << "\t0\t" << if_stage << "\n";

  // ID stage
  log_file_ << "S\t" << insn_id << "\t0\t" << id_stage << "\n";
  log_file_ << "C\t" << idcost << "\n";
  log_file_ << "E\t" << insn_id << "\t0\t" << id_stage << "\n";

  // EX stage
  log_file_ << "S\t" << insn_id << "\t0\t" << ex_stage << "\n";
  log_file_ << "C\t" << excost << "\n";
  log_file_ << "E\t" << insn_id << "\t0\t" << ex_stage << "\n";

  // LS stage
  log_file_ << "S\t" << insn_id << "\t0\t" << ls_stage << "\n";
  log_file_ << "C\t" << lscost << "\n";
  log_file_ << "E\t" << insn_id << "\t0\t" << ls_stage << "\n";

  // WB stage
  log_file_ << "S\t" << insn_id << "\t0\t" << wb_stage << "\n";
  log_file_ << "C\t" << wbcost << "\n";
  log_file_ << "E\t" << insn_id << "\t0\t" << wb_stage << "\n";

  // R: Instruction retire (0 = retire, 1 = flush)
  log_file_ << "R\t" << insn_id << "\t" << insn_id << "\t0\n";

  log_file_.flush();
}

void PipStage::closeLog() {
  if (log_file_.is_open()) {
    log_file_.close();
  }
}

void PipStage::updatecnt() {
  type_cnts[static_cast<uint8_t>(inst_type)]++;
  type_stage_cycles[static_cast<uint8_t>(inst_type)][0] += ifcost;
  type_stage_cycles[static_cast<uint8_t>(inst_type)][1] += idcost;
  type_stage_cycles[static_cast<uint8_t>(inst_type)][2] += excost;
  type_stage_cycles[static_cast<uint8_t>(inst_type)][3] += lscost;
  type_stage_cycles[static_cast<uint8_t>(inst_type)][4] += wbcost;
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
