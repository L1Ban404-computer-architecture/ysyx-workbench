# NPC 构建入口，按平台选择仿真库，并把 RTL 目标转交给 rtl 子目录。
.DEFAULT_GOAL := build

include mk/config.mk

# 默认构建最小平台，指定 PLATFORM=soc 可切换完整 SoC。
PLATFORM ?= core
BEAR ?= bear
RTL_GOALS := verilog lint perf sim-iverilog sim-iverilog-netlist

build:
	@$(MAKE) -C $(PLATFORM)lib build

# 由同一个内部目标转发本次命令指定的全部 RTL 操作。
$(RTL_GOALS): .rtl ; @:

.rtl:
	@$(MAKE) -C rtl $(filter $(RTL_GOALS),$(MAKECMDGOALS))

clangd:
	+@$(BEAR) -- sh -ec '$(MAKE) -B -C corelib; \
		$(MAKE) -B -C soclib; \
		$(MAKE) -B -C optimize build MODEL=branch; \
		$(MAKE) -B -C optimize build MODEL=icache'

clean:
	@rm -rf "$(BUILD_DIR)"
	@rm -f compile_commands.json

.PHONY: build clangd clean $(RTL_GOALS) .rtl
