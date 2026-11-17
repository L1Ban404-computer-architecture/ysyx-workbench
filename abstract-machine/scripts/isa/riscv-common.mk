# RISC-V ISA 公共规则。具体 ISA 文件只设置 march/mabi/ld emulation，
# 这里统一转换为编译、汇编和链接参数。
CROSS_COMPILE ?= riscv64-linux-gnu-

COMMON_CFLAGS := -fno-pic -march=$(RISCV_MARCH) -mabi=$(RISCV_MABI) -mcmodel=medany -mstrict-align
CFLAGS        += $(COMMON_CFLAGS) -static
ASFLAGS       += $(COMMON_CFLAGS) -O0
LDFLAGS       += $(RISCV_LD_EMULATION)

# am/include/am.h 通过 ARCH_H 宏包含对应架构头文件。
ARCH_H := arch/riscv.h

# Both supported base ISAs use software arithmetic helpers.
AM_SRCS += platform/libgcc/div.S \
           platform/libgcc/muldi3.S \
           platform/libgcc/multi3.c \
           platform/libgcc/ashldi3.c \
           platform/libgcc/unsupported-fp.c
