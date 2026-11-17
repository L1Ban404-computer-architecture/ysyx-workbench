# Copyright (c) 2026
# SPDX-License-Identifier: Apache-2.0

SHELL := /bin/bash
.DEFAULT_GOAL := check
CORE_DIR := $(abspath ..)

# Standalone builds default to RV32E; SoC builds derive this from the contract.
RVE ?= 1
ifeq ($(filter $(RVE),0 1),)
$(error RVE must be 0 or 1)
endif
export RVE
ISA_FLAGS := -DRISCV_CORE_RVE=$(RVE)

# 工具与综合参数；变量均可由命令行覆盖，便于接入不同环境。
YOSYS ?= yosys
VERILATOR ?= verilator
YOSYS_STA_HOME ?= $(HOME)/.local/yosys-sta
# 综合顶层。可改为 icache_top 或 riscv_core_sim。
TOP ?= ysyx_25080230
# SoC 顶层时钟叫 clock，其余模块遵循 clk_i。命令行传入的值优先。
ifeq ($(TOP),ysyx_25080230)
CLK_PORT_NAME ?= clock
else
CLK_PORT_NAME ?= clk_i
endif
CLK_FREQ_MHZ ?= 1000
export CLK_PORT_NAME CLK_FREQ_MHZ
PDK ?= nangate45
# 综合产物统一放在项目根 build/；离线扫描为每个点传入独立路径。
PERF_OUT ?= $(CORE_DIR)/build/rtl/perf
# SoC 提交文件：make -C rtl verilog [RVE=0] [VERILOG_OUT=/path/to/output]
# 顶层固定为 ysyx_25080230；输出目录内同时保留转换和回读检查日志。
VERILOG_OUT ?= $(CORE_DIR)/build
VERILOG_DIR := $(abspath $(VERILOG_OUT))
VERILOG_FILE := $(VERILOG_DIR)/ysyx_25080230.v
SYNTH_DIR := $(VERILOG_DIR)/synth/$(PDK)-$(CLK_FREQ_MHZ)MHz
# 顶层参数覆盖，原样交给 read_slang。例如 -GSetCount=8 -GWayCount=2。
# ReplacementPolicy 要写 icache_pkg 的枚举名，整数不能隐式转成该枚举。
SLANG_PARAMS ?=

PERF_DIR := $(abspath $(PERF_OUT))/$(TOP)-$(CLK_FREQ_MHZ)MHz
PERF_NETLIST := $(PERF_DIR)/$(TOP).netlist.v

.PHONY: check perf verilog lint synth

# 本目录下全部 SystemVerilog；生成文件位于项目根 build/，不参与源文件搜索。
HDL_SRCS := $(shell find . -type f \( -name '*.sv' -o -name '*.svh' \) -print | LC_ALL=C sort)
ifeq ($(strip $(HDL_SRCS)),)
$(error 未找到 SystemVerilog 源文件)
endif

# 通过 slang 前端展开顶层，覆盖综合语义检查。
SLANG_FLAGS := $(ISA_FLAGS) -D SYNTHESIS --single-unit --top $(TOP)

check:
	$(YOSYS) -p 'plugin -i slang; read_slang $(SLANG_FLAGS) $(HDL_SRCS)'

# 每次重新生成，避免 RVE 改变后误用旧文件。先写临时文件，经纯 Verilog
# 前端回读检查后再替换正式产物；转换失败时保留上一次成功的文件。
verilog:
	@mkdir -p "$(VERILOG_DIR)"
	@set -e; \
	  trap 'rm -f "$(VERILOG_FILE).tmp"' EXIT; \
	  $(YOSYS) -Q -T -q -l "$(VERILOG_DIR)/yosys.log" \
	    -p 'plugin -i slang' \
	    -p 'read_slang $(ISA_FLAGS) -D SYNTHESIS --single-unit --ignore-assertions --top ysyx_25080230 $(HDL_SRCS)' \
	    -p 'script export_verilog.ys' \
	    -p 'write_verilog -noattr -noparallelcase "$(VERILOG_FILE).tmp"' \
	    -p 'design -reset; read_verilog "$(VERILOG_FILE).tmp"' \
	    -p 'hierarchy -check -top ysyx_25080230; proc; check -assert'; \
	  mv "$(VERILOG_FILE).tmp" "$(VERILOG_FILE)"; \
	  printf 'Generated %s (RVE=%s)\n' "$(VERILOG_FILE)" "$(RVE)"

# 对最终提交的纯 Verilog 做检查；告警按 Verilator 默认规则导致失败。
lint: verilog
	$(VERILATOR) --lint-only --language 1364-2005 --top-module ysyx_25080230 "$(VERILOG_FILE)"

# 综合导出的单文件并运行 STA，复用 perf 的工艺、时钟、映射脚本和约束。
# 用法：make -C rtl synth [RVE=0] [PDK=icsprout55] [CLK_FREQ_MHZ=500]
synth: verilog
	mkdir -p "$(SYNTH_DIR)"
	$(YOSYS) -Q -l "$(SYNTH_DIR)/yosys.log" -p 'tcl $(YOSYS_STA_HOME)/scripts/yosys.tcl ysyx_25080230 $(PDK) $(VERILOG_FILE) $(SYNTH_DIR)/ysyx_25080230.netlist.v'
	set -o pipefail; "$(YOSYS_STA_HOME)/bin/iEDA" -script \
		"$(YOSYS_STA_HOME)/scripts/sta.tcl" "$(YOSYS_STA_HOME)/scripts/default.sdc" \
		"$(SYNTH_DIR)/ysyx_25080230.netlist.v" ysyx_25080230 $(PDK) 2>&1 | tee "$(SYNTH_DIR)/sta.log"

# slang 与工艺映射在同一 Yosys 进程中执行，避免导出 Verilog 后重新解析。
# 上游映射脚本传入空源文件列表，直接使用当前进程已加载的设计。
# 面积预算按讲义使用 nangate45；可覆盖 PDK=icsprout55 做对照。
perf:
	mkdir -p "$(PERF_DIR)"
	$(YOSYS) -Q -l "$(PERF_DIR)/yosys.log" -p 'plugin -i slang; read_slang $(SLANG_FLAGS) $(SLANG_PARAMS) --ignore-assertions $(HDL_SRCS); proc; bwmuxmap; tcl $(YOSYS_STA_HOME)/scripts/yosys.tcl $(TOP) $(PDK) "" $(PERF_NETLIST)'
	set -o pipefail; "$(YOSYS_STA_HOME)/bin/iEDA" -script \
		"$(YOSYS_STA_HOME)/scripts/sta.tcl" "$(YOSYS_STA_HOME)/scripts/default.sdc" \
		"$(PERF_NETLIST)" $(TOP) $(PDK) 2>&1 | tee "$(PERF_DIR)/sta.log"
