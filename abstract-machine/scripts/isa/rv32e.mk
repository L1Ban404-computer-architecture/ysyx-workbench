
RISCV_MARCH := rv32e_zicsr_zifencei
RISCV_MABI  := ilp32e
RISCV_LD_EMULATION := -melf32lriscv

include $(AM_HOME)/scripts/isa/riscv-common.mk

# E 基础指令集同样没有硬件乘除法，补入编译器可能调用的 libgcc helper。
AM_SRCS += platform/libgcc/div.S \
           platform/libgcc/muldi3.S \
           platform/libgcc/multi3.c \
           platform/libgcc/ashldi3.c \
           platform/libgcc/unsupported-fp.c
