
RISCV_MARCH := rv32i_zicsr_zifencei
RISCV_MABI  := ilp32
RISCV_LD_EMULATION := -melf32lriscv

include $(AM_HOME)/scripts/isa/riscv-common.mk
