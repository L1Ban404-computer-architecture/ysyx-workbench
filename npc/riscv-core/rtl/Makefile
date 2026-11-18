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

PERF_ROOT = $(abspath $(PERF_OUT))/$(PERF_FLOW)
PERF_DIR = $(PERF_ROOT)/$(TOP)-$(CLK_FREQ_MHZ)MHz
# CI 的旧口径仅回退 97fa7fc 对 yosys.tcl 的修改，使用其父提交中的官方文件。
OLD_STA_REV := f8339621ad17a009a7fdeea96fe7d0d95ca334a8
OLD_STA_HOME := $(CORE_DIR)/build/rtl/yosys-sta-$(OLD_STA_REV)
PERF_STA_HOME = $(if $(filter old,$(PERF_FLOW)),$(OLD_STA_HOME),$(YOSYS_STA_HOME))

.PHONY: perf-new perf-old verilog lint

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

# 两个口径共用导出、综合、扇出修复和 STA，产物按 new/old 隔离。
# 只报告面积及预算，不因超过预算中断性能评估或参数扫描。
perf-new: PERF_FLOW = new
perf-new: AREA_BUDGET = 16500
perf-old: PERF_FLOW = old
perf-old: AREA_BUDGET = 25000
perf-old: $(OLD_STA_HOME)/scripts/yosys.tcl
perf-new perf-old:
	$(MAKE) verilog VERILOG_OUT="$(PERF_DIR)/rtl"
	flock "$(PERF_STA_HOME)" $(MAKE) -C "$(PERF_STA_HOME)" sta DESIGN=$(TOP) PDK=$(PDK) \
	  CLK_FREQ_MHZ=$(CLK_FREQ_MHZ) CLK_PORT_NAME=$(CLK_PORT_NAME) \
	  RTL_FILES="$(PERF_DIR)/rtl/$(TOP).v" O="$(PERF_ROOT)"
	@awk '/Chip area for module/ { area = $$NF } END { \
	  if (area == "") exit 1; \
	  printf "Final area (%s): %s; CPU Nangate45 budget: %s\n", \
	    "$(PERF_FLOW)", area, "$(AREA_BUDGET)"; \
	}' "$(PERF_DIR)/yosys-fixed.log"

# 保留上游工作树；首次使用时在 build/ 中准备旧脚本，其余文件沿用当前 CI 工具。
$(OLD_STA_HOME)/scripts/yosys.tcl:
	@mkdir -p "$(dir $(OLD_STA_HOME))"
	@set -e; \
	  stage=$$(mktemp -d "$(OLD_STA_HOME).XXXXXX"); \
	  trap 'rm -rf "$$stage"' EXIT; \
	  cp -r "$(YOSYS_STA_HOME)/Makefile" "$(YOSYS_STA_HOME)/scripts" "$$stage/"; \
	  ln -s "$(abspath $(YOSYS_STA_HOME))/bin" "$$stage/bin"; \
	  ln -s "$(abspath $(YOSYS_STA_HOME))/pdk" "$$stage/pdk"; \
	  curl -fLsS "https://raw.githubusercontent.com/OSCPU/yosys-sta/$(OLD_STA_REV)/scripts/yosys.tcl" \
	    -o "$$stage/scripts/yosys.tcl"; \
	  mv -T "$$stage" "$(OLD_STA_HOME)"
