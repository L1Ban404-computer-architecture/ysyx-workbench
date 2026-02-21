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
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out ./mill -i $(ISA).runMain Soc

# Generate ARCHIVES from Verilog sources
VERILATOR_DIR = $(BUILD_DIR)/verilator
VERILATOR_CXXFLAGS += $(call remove_quote,$(CONFIG_CC_OPT))
VERILATOR_CXXFLAGS += $(if $(CONFIG_WAVE_OUTPUT), --trace-fst --trace-threads 2)
VERILATOR_CXXFLAGS += -O2 --cc -j --build --autoflush
VERILATOR_CXXFLAGS += --prefix Vtop --Mdir $(VERILATOR_DIR)
VERILATOR_CXXFLAGS += --timescale "1ns/1ns" --no-timing --top-module ysyxSoCFull
VERILATOR_CXXFLAGS += -I$(abspath $(SOC_HOME)/perip/uart16550/rtl) -I$(abspath $(SOC_HOME)/perip/spi/rtl)
# Resources are already included by Chisel in the generated files
# VSRCS += $(shell find $(abspath $(RTL_DIR)/resources/) -type f \( -name "*.v" -o -name "*.sv" \))
VSRCS += $(shell find $(abspath $(SOC_HOME)/perip/) -type f \( -name "*.v" -o -name "*.sv" \))
VSRCS += $(SOC_HOME)/build/ysyxSoCFull.v

$(VERILATOR_DIR)/libVtop.a: soc_build $(VLIST) $(VSRCS)
	@verilator $(VERILATOR_CXXFLAGS)\
	    $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))\
	    $(VSRCS)

soc_build:
	@$(MAKE) -C $(SOC_HOME)

rtl: $(VLIST)

verilate: $(VERILATOR_DIR)/libVtop.a

.PHONY: rtl soc_build verilate
