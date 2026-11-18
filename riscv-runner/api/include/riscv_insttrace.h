#ifndef RISCV_INSTTRACE_H
#define RISCV_INSTTRACE_H

/* 离线退休指令轨迹，与模型 ABI 独立。整数采用小端序，字段间无填充。
 * 文件头（24 字节）包含 magic[4]、uint16 version、uint16 header_size、
 *   uint16 record_size, uint8 xlen, uint8 instruction_bytes,
 *   uint32 gpr_count, uint64 platform_id.
 * 记录（26 字节）包含 uint64 instid、uint32 pc、uint32 instr、
 *   uint32 next_pc, uint32 target, uint8 kind, uint8 taken.
 * next_pc 是架构上的下一条 PC，包含异常改道。instid 是模型分配的标识。
 * 条件分支和 JAL 的 target 按指令解码，条件分支未跳转时仍记录编码目标。
 * JALR 的 target 取 next_pc，JAL 和 JALR 的 taken 恒为 1。
 * 普通指令的 target 和 taken 均为零。
 * 控制流仅按合法 RV32I/RV32E 编码分类，格式没有独立的异常事件字段。
 */
#define RV_INSTTRACE_MAGIC "ITRC"
#define RV_INSTTRACE_VERSION 1u
#define RV_INSTTRACE_HEADER_SIZE 24u
#define RV_INSTTRACE_RECORD_SIZE 26u

#define RV_INSTTRACE_KIND_NONE 0u
#define RV_INSTTRACE_KIND_BRANCH 1u
#define RV_INSTTRACE_KIND_JAL 2u
#define RV_INSTTRACE_KIND_JALR 3u

#endif
