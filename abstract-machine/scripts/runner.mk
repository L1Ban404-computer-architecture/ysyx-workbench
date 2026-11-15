# runner 是统一的 RISC-V 运行器入口。AM 只消费 runner 已发布的契约，
# 不在构建过程中生成或改写兄弟项目中的配置文件。
include $(AM_HOME)/../scripts/platform.mk
RUNNER_CONTRACT_DIR := $(CONTRACT_DIR)
RUNNER_CONTRACT_MK := $(CONTRACT_MK)
RUNNER_CONTRACT_H := $(CONTRACT_H)

RUNNER_CONTRACT_ERROR := $(shell python3 $(AM_HOME)/tools/check-runner-contract.py $(RUNNER_CONTRACT_MK) 2>&1)
ifneq ($(strip $(RUNNER_CONTRACT_ERROR)),)
$(error invalid runner contract: $(RUNNER_CONTRACT_ERROR))
endif
RUNNER_CONTRACT_FINGERPRINT := $(shell python3 $(AM_HOME)/tools/check-runner-contract.py --fingerprint $(RUNNER_CONTRACT_MK))

remove_quote = $(patsubst "%",%,$(1))
RUNNER_CONTRACT_ISA := $(call remove_quote,$(CONFIG_ISA))

# runner 的 contract 使用 riscv32/riscv32e 这类平台名；AM 内部仍使用
# rv32i/rv32e 这类工具链 ISA 脚本名。当前 contract 尚未表达 M 扩展，
# 因此默认映射到不带 M 的规则。
RUNNER_AM_ISA_riscv32 := rv32i
RUNNER_AM_ISA_riscv32e := rv32e
RUNNER_AM_ISA := $(RUNNER_AM_ISA_$(RUNNER_CONTRACT_ISA))

# 先装入 ISA 规则，再装入平台规则。这样 ISA 规则追加的 AM_SRCS 不会
# 被平台基础源码覆盖。
include $(AM_HOME)/scripts/isa/$(RUNNER_AM_ISA).mk
include $(AM_HOME)/scripts/platform/riscv-runner.mk
