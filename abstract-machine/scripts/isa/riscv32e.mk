
RISCV_MARCH := rv32e_zicsr_zifencei
RISCV_MABI  := ilp32e
RISCV_LD_EMULATION := -melf32lriscv

include $(AM_HOME)/scripts/isa/riscv-common.mk
