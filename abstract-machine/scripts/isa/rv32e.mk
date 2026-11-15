ISA := rv32e

RISCV_MARCH := rv32e_zicsr_zifencei
RISCV_MABI  := ilp32e
RISCV_LD_EMULATION := -melf32lriscv

include $(AM_HOME)/scripts/isa/riscv-common.mk

# E 基础指令集同样没有硬件乘除法，补入编译器可能调用的 libgcc helper。
AM_SRCS += riscv-runner/libgcc/div.S \
           riscv-runner/libgcc/muldi3.S \
           riscv-runner/libgcc/multi3.c \
           riscv-runner/libgcc/ashldi3.c \
           riscv-runner/libgcc/unsupported-fp.c
