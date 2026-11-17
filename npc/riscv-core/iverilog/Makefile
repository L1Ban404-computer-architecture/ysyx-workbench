.DEFAULT_GOAL := run
.DELETE_ON_ERROR:

NPC_HOME := $(abspath ../..)
include $(NPC_HOME)/../Makefile
RVE ?= 1
ifeq ($(filter $(RVE),0 1),)
$(error RVE must be 0 or 1)
endif

IVERILOG ?= iverilog
VVP ?= vvp
RTL ?= $(NPC_HOME)/build/ysyx_25080230.v
BUILD_DIR := $(abspath ../build/iverilog/$(if $(filter 1,$(RVE)),riscv32e,riscv32))
RTL_SIM := $(BUILD_DIR)/rtl.vvp
NETLIST_SIM := $(BUILD_DIR)/netlist.vvp
MAX_CYCLES ?= 100000000
WAVE ?=
DUMP_FORMAT := $(if $(filter %.fst,$(WAVE)),fst,vcd)
IVERILOG_FLAGS := -g2012 -Wall -Wno-timescale -s tb -DRISCV_CORE_RVE=$(RVE)

ifneq ($(filter run run-netlist,$(or $(MAKECMDGOALS),run)),)
ifeq ($(strip $(IMG)),)
$(error IMG must point to a riscv32e-npc or riscv32-npc .bin file)
endif
endif
ifneq ($(filter build-netlist run-netlist,$(MAKECMDGOALS)),)
ifeq ($(strip $(NETLIST)),)
$(error NETLIST must point to the synthesized CPU Verilog)
endif
ifeq ($(strip $(CELLS)),)
$(error CELLS must point to the standard-cell Verilog models)
endif
endif

build: tb.sv axi_memory.sv
	$(MAKE) -C ../rtl verilog TOP=ysyx_25080230 VERILOG_OUT="$(abspath $(dir $(RTL)))"
	@mkdir -p "$(BUILD_DIR)"
	$(IVERILOG) $(IVERILOG_FLAGS) -o "$(RTL_SIM)" tb.sv axi_memory.sv "$(RTL)"

build-netlist: tb.sv axi_memory.sv $(NETLIST) $(CELLS)
	@mkdir -p "$(BUILD_DIR)"
	$(IVERILOG) $(IVERILOG_FLAGS) -o "$(NETLIST_SIM)" tb.sv axi_memory.sv "$(NETLIST)" "$(CELLS)"

run: build
run-netlist: build-netlist
run run-netlist:
	$(if $(WAVE),@mkdir -p "$(dir $(abspath $(WAVE)))")
	@$(VVP) "$(if $(filter run-netlist,$@),$(NETLIST_SIM),$(RTL_SIM))" $(if $(WAVE),-$(DUMP_FORMAT)) \
	  "+image=$(abspath $(IMG))" "+max_cycles=$(MAX_CYCLES)" \
	  $(if $(WAVE),"+wave=$(abspath $(WAVE))"); \
	status=$$?; \
	flock "$(YSYX_HOME)/.git" $(MAKE) -s -C "$(YSYX_HOME)" .git_commit \
	  MSG="sim RTL, Icarus: $@, Exit: $$status"; \
	exit $$status

.PHONY: build build-netlist run run-netlist
