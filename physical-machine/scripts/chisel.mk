# Makefile for NPC RTL simulation using Verilator
ISA ?= riscv32e
BUILD_DIR = $(NPC_HOME)/build
$(shell mkdir -p $(BUILD_DIR))

# Generate VSRC from Chisel sources
RTL_DIR = $(NPC_HOME)/rtl/$(ISA)
SCALASRCS = $(shell find $(abspath $(RTL_DIR)/src/) -name "*.scala")
VLIST = $(BUILD_DIR)/generate/filelist.f
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(ISA).run

# Generate ARCHIVES from Verilog sources
VERILATOR_DIR = $(BUILD_DIR)/verilator
VERILATOR_CXXFLAGS = --warning-off PINNOTFOUND --cc --build --trace-fst --prefix Vtop --Mdir $(VERILATOR_DIR)
VSRCS = $(shell find $(abspath $(RTL_DIR)/resources/) -name "*.v" -or -name "*.sv")
$(VERILATOR_DIR)/libVtop.a: $(VLIST) $(VSRCS)
	@verilator $(VERILATOR_CXXFLAGS)\
	    $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))\
	    $(VSRCS)

rtl: $(VLIST)

verilate: $(VERILATOR_DIR)/libVtop.a

.PHONY: rtl verilate
