SHELL := /bin/bash
.DEFAULT_GOAL := lint
CORE_DIR := $(abspath ..)
YSYX_HOME ?= $(abspath ../../..)

RVE ?= 1
ifeq ($(filter $(RVE),0 1),)
$(error RVE must be 0 or 1)
endif
export RVE
ISA_FLAGS := -DRISCV_CORE_RVE=$(RVE)

YOSYS ?= yosys
VERILATOR ?= verilator
YOSYS_STA_HOME := $(YSYX_HOME)/yosys-sta
TOP ?= ysyx_25080230
ifeq ($(TOP),ysyx_25080230)
CLK_PORT_NAME ?= clock
else
CLK_PORT_NAME ?= clk_i
endif
CLK_FREQ_MHZ ?= 500
export CLK_PORT_NAME CLK_FREQ_MHZ
PDK ?= nangate45
PERF_OUT ?= $(CORE_DIR)/build/rtl/perf
VERILOG_OUT ?= $(CORE_DIR)/build
VERILOG_DIR := $(abspath $(VERILOG_OUT))
VERILOG_FILE := $(VERILOG_DIR)/$(TOP).v
SLANG_PARAMS ?=

PERF_ROOT = $(abspath $(PERF_OUT))/$(PERF_FLOW)
PERF_DIR = $(PERF_ROOT)/$(TOP)-$(CLK_FREQ_MHZ)MHz
OLD_STA_REV := f8339621ad17a009a7fdeea96fe7d0d95ca334a8
OLD_STA_HOME := $(CORE_DIR)/build/rtl/yosys-sta-$(OLD_STA_REV)
PERF_STA_HOME = $(if $(filter old,$(PERF_FLOW)),$(OLD_STA_HOME),$(YOSYS_STA_HOME))

.PHONY: perf-new perf-old verilog lint

HDL_SRCS := $(shell find . -type f \( -name '*.sv' -o -name '*.svh' \) -print | LC_ALL=C sort)
ifeq ($(strip $(HDL_SRCS)),)
$(error 未找到 SystemVerilog 源文件)
endif

SLANG_FLAGS := $(ISA_FLAGS) -D SYNTHESIS --single-unit --top $(TOP)

verilog:
	@mkdir -p "$(VERILOG_DIR)"
	@set -e; \
	  trap 'rm -f "$(VERILOG_FILE).tmp"' EXIT; \
	  $(YOSYS) -Q -T -q -l "$(VERILOG_DIR)/yosys.log" \
	    -p 'plugin -i slang' \
	    -p 'read_slang $(SLANG_FLAGS) $(SLANG_PARAMS) $(HDL_SRCS)' \
	    -p 'hierarchy -check -top $(TOP)' \
	    -p 'script export_verilog.ys' \
	    -p 'write_verilog -noattr -noparallelcase "$(VERILOG_FILE).tmp"' \
	    -p 'design -reset; read_verilog "$(VERILOG_FILE).tmp"' \
	    -p 'hierarchy -check -top $(TOP); proc; check -assert'; \
	  mv "$(VERILOG_FILE).tmp" "$(VERILOG_FILE)"; \
	  printf 'Generated %s (RVE=%s)\n' "$(VERILOG_FILE)" "$(RVE)"

lint: verilog
	$(VERILATOR) --lint-only --language 1364-2005 --top-module $(TOP) "$(VERILOG_FILE)"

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
