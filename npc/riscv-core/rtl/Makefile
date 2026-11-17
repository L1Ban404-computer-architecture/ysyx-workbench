SHELL := /bin/bash
.DEFAULT_GOAL := lint
CORE_DIR := $(abspath ..)
YSYX_HOME ?= $(abspath ../../..)

# Hardware builds default to RV32E; RVE=0 selects RV32I.
RVE ?= 1
ifeq ($(filter $(RVE),0 1),)
$(error RVE must be 0 or 1)
endif
export RVE
ISA_FLAGS := -DRISCV_CORE_RVE=$(RVE)

# 工具与综合参数；变量均可由命令行覆盖，便于接入不同环境。
YOSYS ?= yosys
VERILATOR ?= verilator
# Use the workspace flow for native builds too; override explicitly on the command line.
YOSYS_STA_HOME := $(YSYX_HOME)/yosys-sta
# 综合顶层。可改为 icache_top 或 riscv_core_sim。
TOP ?= ysyx_25080230
# SoC 顶层时钟叫 clock，其余模块遵循 clk_i。命令行传入的值优先。
ifeq ($(TOP),ysyx_25080230)
CLK_PORT_NAME ?= clock
else
CLK_PORT_NAME ?= clk_i
endif
CLK_FREQ_MHZ ?= 500
export CLK_PORT_NAME CLK_FREQ_MHZ
PDK ?= nangate45
# 综合产物统一放在项目根 build/；离线扫描为每个点传入独立路径。
PERF_OUT ?= $(CORE_DIR)/build/rtl/perf
# 导出的单文件供综合、lint 和四值仿真共用；默认顶层满足提交命名要求。
VERILOG_OUT ?= $(CORE_DIR)/build
VERILOG_DIR := $(abspath $(VERILOG_OUT))
VERILOG_FILE := $(VERILOG_DIR)/$(TOP).v
# 顶层参数覆盖，原样交给 read_slang。例如 -GSetCount=8 -GWayCount=2。
# ReplacementPolicy 要写 icache_pkg 的枚举名，整数不能隐式转成该枚举。
SLANG_PARAMS ?=

PERF_DIR := $(abspath $(PERF_OUT))/$(TOP)-$(CLK_FREQ_MHZ)MHz

.PHONY: perf verilog lint

# 本目录下全部 SystemVerilog；生成文件位于项目根 build/，不参与源文件搜索。
HDL_SRCS := $(shell find . -type f \( -name '*.sv' -o -name '*.svh' \) -print | LC_ALL=C sort)
ifeq ($(strip $(HDL_SRCS)),)
$(error 未找到 SystemVerilog 源文件)
endif

# slang 前端参数用于综合和性能分析。
SLANG_FLAGS := $(ISA_FLAGS) -D SYNTHESIS --single-unit --top $(TOP)

# 每次重新生成，避免 RVE 改变后误用旧文件。先写临时文件，经纯 Verilog
# 前端回读检查后再替换正式产物；转换失败时保留上一次成功的文件。
verilog:
	@mkdir -p "$(VERILOG_DIR)"
	@set -e; \
	  trap 'rm -f "$(VERILOG_FILE).tmp"' EXIT; \
	  $(YOSYS) -Q -T -q -l "$(VERILOG_DIR)/yosys.log" \
	    -p 'plugin -i slang' \
	    -p 'read_slang $(SLANG_FLAGS) $(SLANG_PARAMS) --ignore-assertions $(HDL_SRCS)' \
	    -p 'hierarchy -check -top $(TOP)' \
	    -p 'script export_verilog.ys' \
	    -p 'write_verilog -noattr -noparallelcase "$(VERILOG_FILE).tmp"' \
	    -p 'design -reset; read_verilog "$(VERILOG_FILE).tmp"' \
	    -p 'hierarchy -check -top $(TOP); proc; check -assert'; \
	  mv "$(VERILOG_FILE).tmp" "$(VERILOG_FILE)"; \
	  printf 'Generated %s (RVE=%s)\n' "$(VERILOG_FILE)" "$(RVE)"

# 对最终提交的纯 Verilog 做检查；告警按 Verilator 默认规则导致失败。
lint: verilog
	$(VERILATOR) --lint-only --language 1364-2005 --top-module $(TOP) "$(VERILOG_FILE)"

# 原生性能评估与提交后的评估使用同一份导出 RTL 和官方完整流程。
# 参数扫描各自在 PERF_DIR 内导出，支持 TOP / SLANG_PARAMS 并行配置。
# 最终面积读取 yosys-fixed.log；官方共享配置的写入通过目录锁串行。
perf:
	$(MAKE) verilog VERILOG_OUT="$(PERF_DIR)/rtl"
	flock "$(YOSYS_STA_HOME)" $(MAKE) -C "$(YOSYS_STA_HOME)" sta DESIGN=$(TOP) PDK=$(PDK) \
	  CLK_FREQ_MHZ=$(CLK_FREQ_MHZ) CLK_PORT_NAME=$(CLK_PORT_NAME) \
	  RTL_FILES="$(PERF_DIR)/rtl/$(TOP).v" O="$(abspath $(PERF_OUT))"
