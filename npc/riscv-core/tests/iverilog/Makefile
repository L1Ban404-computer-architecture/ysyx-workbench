.DEFAULT_GOAL := run
PLATFORM := npc
include ../../../scripts/platform.mk
IVERILOG ?= iverilog
VVP ?= vvp
BUILD_DIR := $(YSYX_HOME)/npc/build/iverilog
DUT := $(YSYX_HOME)/npc/build/ysyx_25080230.v
TARGET := $(BUILD_DIR)/rtl.vvp
GATE_TARGET := $(BUILD_DIR)/gate.vvp
MAX_CYCLES ?= 100000000
KEYS := MEMORY_RAM_BASE MEMORY_RAM_SIZE DEVICE_UART16550_BASE
DEFINES := $(foreach key,$(KEYS),-D "CONFIG_$(key)=$(subst 0x,32'h,$(CONFIG_$(key)))")
$(TARGET): tb.sv axi_memory.sv $(DUT) $(CONTRACT_MK) Makefile
	@mkdir -p $(BUILD_DIR)
	$(IVERILOG) -g2012 -Wall -Wno-timescale -s tb $(DEFINES) -o $@ tb.sv axi_memory.sv $(DUT)
$(GATE_TARGET): tb.sv axi_memory.sv $(NETLIST) $(CELLS) $(CONTRACT_MK) Makefile
	@test -f "$(NETLIST)" -a -f "$(CELLS)" || { echo 'NETLIST and CELLS must be existing files'; exit 2; }
	@mkdir -p $(BUILD_DIR)
	$(IVERILOG) -g2012 -Wall -Wno-timescale -s tb $(DEFINES) -o $@ tb.sv axi_memory.sv "$(NETLIST)" "$(CELLS)"
run: $(TARGET)
run-gate: $(GATE_TARGET)
run run-gate:
	@test -f "$(IMG)" || { echo 'IMG must be an existing binary image'; exit 2; }
	$(if $(WAVE),@mkdir -p "$(dir $(abspath $(WAVE)))")
	$(VVP) $< $(if $(filter %.fst,$(WAVE)),-fst) "+image=$(IMG)" "+max_cycles=$(MAX_CYCLES)" $(if $(WAVE),"+wave=$(abspath $(WAVE))")
.PHONY: run run-gate
