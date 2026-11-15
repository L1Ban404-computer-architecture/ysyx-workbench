#ifndef RISCV_INSTTRACE_H
#define RISCV_INSTTRACE_H

/* Offline retired-instruction trace, independent of the model ABI.
 * All integers are little endian, with no padding.
 * Header (24 bytes): magic[4], uint16 version, uint16 header_size,
 *   uint16 record_size, uint8 xlen, uint8 instruction_bytes,
 *   uint32 gpr_count, uint64 platform_id.
 * Record (26 bytes): uint64 instid, uint32 pc, uint32 instr,
 *   uint32 next_pc, uint32 target, uint8 kind, uint8 taken.
 * next_pc is the architectural next PC, including exception redirects.
 * instid is an opaque model identifier, not a retirement counter or timestamp.
 * Conditional target is the encoded destination, including when untaken.
 * JAL target is encoded; JALR target is next_pc. Both have taken=1.
 * Ordinary instructions have target=0 and taken=0.
 * Control-flow classification covers legal RV32I/RV32E encodings and does not
 * distinguish faults on those instructions; no independent trap event exists.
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
