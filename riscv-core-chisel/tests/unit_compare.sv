// SPDX-License-Identifier: Apache-2.0
// Compare normalized decode, ALU/branch behavior, and CSR commits with the original RTL.
module unit_compare
  import riscv_core_pkg::*;
(
  input logic clk,
  input logic rst_n,
  input logic [31:0] instr, a, b, target,
  input logic [3:0] aluOp, branchOp,
  input logic [2:0] csrReadIndex, csrIndex,
  input logic [1:0] csrOp,
  input logic [31:0] csrWdata, trapEpc, trapTval,
  input logic [3:0] trapCause,
  output logic [31:0] decodeMismatch,
  output logic [31:0] executeMismatch,
  output logic [31:0] csrMismatch
);
  decode_result_t original;
  word_t originalImm, originalAlu, originalTarget;
  logic originalTaken;
  decoder referenceDecode(.instr_i(instr), .decode_o(original));
  imm_gen referenceImm(.instr_i(instr[31:7]), .imm_type_i(original.imm_type), .imm_o(originalImm));
  alu referenceAlu(.alu_op_i(alu_op_e'(aluOp)), .operand_a_i(a), .operand_b_i(b), .result_o(originalAlu));
  branch_unit referenceBranch(.branch_op_i(branch_op_e'(branchOp)), .rs1_value_i(a),
    .rs2_value_i(b), .alu_target_i(target), .taken_o(originalTaken), .target_pc_o(originalTarget));

  csr_read_if readPort();
  csr_commit_if commitPort();
  csr_status_if statusPort();
  csr_state_payload_t originalNext;
  assign readPort.index = csr_index_e'(csrReadIndex);
  assign commitPort.payload = '{op:csr_commit_op_e'(csrOp), index:csr_index_e'(csrIndex),
    wdata:csrWdata, trap_epc:trapEpc, trap_cause:exception_cause_e'(trapCause), trap_tval:trapTval};
  csr_unit referenceCsr(.clk_i(clk), .rst_ni(rst_n), .csr_read(readPort),
    .commit(commitPort), .status(statusPort), .debug_o(originalNext));

  logic [4:0] rs1, rs2, rd;
  logic rs1Used, rs2Used, opAPc, opBImm, memSignExt, csrWrite, csrUseImm, fenceI, illegal;
  logic [3:0] decodedAlu, decodedBranch;
  logic [1:0] memCmd, memSize, csrCmd, systemOp;
  logic [2:0] wbSel, decodedCsrIndex;
  word_t imm, aluResult, branchTarget, csrReadData, mtvec, mepc;
  logic branchTaken;
  csr_state_payload_t nextCsr;
  UnitHarness implementation(
    .clock(clk), .reset(!rst_n), .io_instr(instr),
    .io_decoded_rs1(rs1), .io_decoded_rs2(rs2), .io_decoded_rd(rd),
    .io_decoded_rs1Used(rs1Used), .io_decoded_rs2Used(rs2Used),
    .io_decoded_aluOp(decodedAlu), .io_decoded_opAPc(opAPc), .io_decoded_opBImm(opBImm),
    .io_decoded_branchOp(decodedBranch), .io_decoded_memCmd(memCmd),
    .io_decoded_memSize(memSize), .io_decoded_memSignExt(memSignExt), .io_decoded_wbSel(wbSel),
    .io_decoded_csrCmd(csrCmd), .io_decoded_csrIndex(decodedCsrIndex),
    .io_decoded_csrWrite(csrWrite), .io_decoded_csrUseImm(csrUseImm),
    .io_decoded_systemOp(systemOp), .io_decoded_fenceI(fenceI),
    .io_decoded_illegal(illegal), .io_decoded_imm(imm),
    .io_a(a), .io_b(b), .io_aluOp(aluOp), .io_branchOp(branchOp), .io_target(target),
    .io_aluResult(aluResult), .io_branchTaken(branchTaken), .io_branchTarget(branchTarget),
    .io_csrReadIndex(csrReadIndex), .io_csrReadData(csrReadData),
    .io_csrCommit_op(csrOp), .io_csrCommit_index(csrIndex), .io_csrCommit_wdata(csrWdata),
    .io_csrCommit_trapEpc(trapEpc), .io_csrCommit_trapCause(trapCause), .io_csrCommit_trapTval(trapTval),
    .io_csrNext_mstatus(nextCsr.mstatus), .io_csrNext_mtvec(nextCsr.mtvec),
    .io_csrNext_mepc(nextCsr.mepc), .io_csrNext_mcause(nextCsr.mcause), .io_csrNext_mtval(nextCsr.mtval),
    .io_mtvec(mtvec), .io_mepc(mepc)
  );

  assign decodeMismatch = {11'b0,
    original.reg_addr.rs1_addr != rs1, original.reg_addr.rs2_addr != rs2,
    original.reg_addr.rd_addr != rd, original.reg_addr.rs1_used != rs1Used,
    original.reg_addr.rs2_used != rs2Used, original.ctrl.alu_op != decodedAlu,
    original.ctrl.op_a_sel != opAPc, original.ctrl.op_b_sel != opBImm,
    original.ctrl.branch_op != decodedBranch, original.ctrl.mem_cmd != memCmd,
    original.ctrl.mem_size != memSize, original.ctrl.mem_sign_ext != memSignExt,
    original.ctrl.wb_sel != wbSel, original.ctrl.csr.cmd != csrCmd,
    original.ctrl.csr.index != decodedCsrIndex, original.ctrl.csr.write != csrWrite,
    original.ctrl.csr_use_imm != csrUseImm, original.ctrl.system_op != systemOp,
    original.ctrl.fence_i != fenceI, original.illegal != illegal, originalImm != imm};
  assign executeMismatch = {29'b0, originalAlu != aluResult,
    originalTaken != branchTaken, originalTarget != branchTarget};
  assign csrMismatch = {24'b0, readPort.data != csrReadData,
    originalNext.mstatus != nextCsr.mstatus, originalNext.mtvec != nextCsr.mtvec,
    originalNext.mepc != nextCsr.mepc, originalNext.mcause != nextCsr.mcause,
    originalNext.mtval != nextCsr.mtval, statusPort.mtvec != mtvec, statusPort.mepc != mepc};
endmodule
