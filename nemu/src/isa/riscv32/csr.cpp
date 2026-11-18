#include "isa/riscv32/csr.hpp"

namespace nemu::riscv32 {
namespace {

constexpr std::uint32_t kCsrMvendorid = 0xf11;
constexpr std::uint32_t kCsrMarchid = 0xf12;
constexpr std::uint32_t kCsrMstatus = 0x300;
constexpr std::uint32_t kCsrMtvec = 0x305;
constexpr std::uint32_t kCsrMepc = 0x341;
constexpr std::uint32_t kCsrMcause = 0x342;
constexpr std::uint32_t kCsrMtval = 0x343;
constexpr Word kMstatusMie = Word{1} << 3;
constexpr Word kMstatusMpie = Word{1} << 7;
constexpr Word kMstatusMpp = Word{3} << 11;

}  // namespace

void resetCpu(Cpu &cpu) noexcept {
  cpu = Cpu{};
  cpu.pc = CONFIG_RESET_VECTOR;
  cpu.mstatus = kMstatusMpp;
}

bool readCsr(const Cpu &cpu, std::uint32_t csr, Word *value) noexcept {
  switch (csr) {
    // ysyx 平台身份 CSR。地址编码本身将二者标记为只读，因此不保存到 Cpu 状态。
    case kCsrMvendorid: *value = 0x79737978u; return true;
    case kCsrMarchid: *value = 25080230u; return true;
    case kCsrMstatus: *value = cpu.mstatus; return true;
    case kCsrMtvec: *value = cpu.mtvec; return true;
    case kCsrMepc: *value = cpu.mepc; return true;
    case kCsrMcause: *value = cpu.mcause; return true;
    case kCsrMtval: *value = cpu.mtval; return true;
    default: return false;
  }
}

bool writeCsr(Cpu &cpu, std::uint32_t csr, Word value) noexcept {
  switch (csr) {
    case kCsrMstatus:
      // 与核心一致：仅 MIE/MPIE 可写，MPP 固定 M-mode，其余位读零。
      cpu.mstatus = (value & (kMstatusMie | kMstatusMpie)) | kMstatusMpp;
      return true;
    // 仅支持 direct mtvec，清除 MODE 低两位。
    case kCsrMtvec: cpu.mtvec = value & ~Word{3}; return true;
    case kCsrMepc: cpu.mepc = value; return true;
    case kCsrMcause: cpu.mcause = value; return true;
    case kCsrMtval: cpu.mtval = value; return true;
    default: return false;
  }
}

Address raiseTrap(Cpu &cpu, Word cause, Address epc) noexcept {
  cpu.mepc = epc;
  cpu.mcause = cause;
  cpu.mtval = 0;
  // trap entry: MPIE <- MIE，MIE <- 0，MPP <- M-mode。
  if ((cpu.mstatus & kMstatusMie) != 0) cpu.mstatus |= kMstatusMpie;
  else cpu.mstatus &= ~kMstatusMpie;
  cpu.mstatus &= ~kMstatusMie;
  cpu.mstatus = (cpu.mstatus & ~kMstatusMpp) | kMstatusMpp;
  return cpu.mtvec;
}

Address returnFromTrap(Cpu &cpu) noexcept {
  // mret: MIE <- MPIE，MPIE <- 1。模型始终保持机器态，因此 MPP 不降权。
  if ((cpu.mstatus & kMstatusMpie) != 0) cpu.mstatus |= kMstatusMie;
  else cpu.mstatus &= ~kMstatusMie;
  cpu.mstatus |= kMstatusMpie;
  cpu.mstatus = (cpu.mstatus & ~kMstatusMpp) | kMstatusMpp;
  return cpu.mepc;
}

}  // namespace nemu::riscv32
