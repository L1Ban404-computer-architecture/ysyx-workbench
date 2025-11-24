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
VERILATOR_CXXFLAGS = --cc --build --trace-fst --threads 4 --prefix Vtop --Mdir $(VERILATOR_DIR)
VSRCS = $(shell find $(abspath $(RTL_DIR)/resources/) -name "*.v" -or -name "*.sv")
RTL_ARCHIVES = $(VERILATOR_DIR)/libVtop.a
$(RTL_ARCHIVES): $(VLIST) $(VSRCS)
	@verilator $(VERILATOR_CXXFLAGS)\
	    $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))\
	    $(VSRCS)

# Build NPC binary
TEST_DIR = $(NPC_HOME)/testbench
CSRCS = $(shell find $(TEST_DIR)/ -name "*.c" -or -name "*.cc" -or -name "*.cpp")
INCXXFLAGS = -I$(TEST_DIR)/include -I$(VERILATOR_DIR) -I$(VERILATOR_HOME)/include -I$(VERILATOR_HOME)/include/vltstd
OBJS = $(addprefix $(BUILD_DIR)/, $(addsuffix .o, $(basename $(patsubst $(NPC_HOME)/%,%,$(CSRCS)))))
override CXXFLAGS += -MMD -O3 $(INCXXFLAGS)

rtl: $(VLIST)

verilate: $(RTL_ARCHIVES)

.PHONY: rtl verilate
