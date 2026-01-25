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
VERILATOR_CXXFLAGS += $(call remove_quote,$(CONFIG_CC_OPT))
VERILATOR_CXXFLAGS += $(if $(CONFIG_CC_LTO),-flto,)
VERILATOR_CXXFLAGS += $(if $(CONFIG_CC_DEBUG),-Og -ggdb3,)
VERILATOR_CXXFLAGS += $(if $(CONFIG_CC_ASAN),-fsanitize=address,)
VERILATOR_CXXFLAGS += $(if $(CONFIG_WAVE_OUTPUT), --trace-fst --trace-max-size 1073741824)  # 1GB
VERILATOR_CXXFLAGS += --cc --build --autoflush --prefix Vtop --Mdir $(VERILATOR_DIR)
VERILATOR_CXXFLAGS += --timescale "1ns/1ns" --no-timing --top-module ysyxSoCFull
VERILATOR_CXXFLAGS += -I$(abspath $(SOC_HOME)/perip/uart16550/rtl) -I$(abspath $(SOC_HOME)/perip/spi/rtl)
VSRCS += $(shell find $(abspath $(RTL_DIR)/resources/) -type f \( -name "*.v" -o -name "*.sv" \))
VSRCS += $(shell find $(abspath $(SOC_HOME)/perip/) -type f \( -name "*.v" -o -name "*.sv" \))
VSRCS += $(SOC_HOME)/build/ysyxSoCFull.v

$(VERILATOR_DIR)/libVtop.a: $(VLIST) $(VSRCS)
	@verilator $(VERILATOR_CXXFLAGS)\
	    $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))\
	    $(VSRCS)

rtl: $(VLIST)

verilate: $(VERILATOR_DIR)/libVtop.a

.PHONY: rtl verilate
