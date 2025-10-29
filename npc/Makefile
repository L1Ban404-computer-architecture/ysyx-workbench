# Makefile for NPC RTL simulation using Verilator
BIN = $(BUILD_DIR)/npc
override ISA = riscv32
IMAGE ?= $(NPC_HOME)/testbench/image/image.s
BUILD_DIR = $(NPC_HOME)/build
$(shell mkdir -p $(BUILD_DIR))
.DEFAULT_GOAL := all

# Generate VSRC from Chisel sources
RTL_DIR = $(NPC_HOME)/rtl/$(ISA)
SCALASRCS = $(shell find $(abspath $(RTL_DIR)/src/) -name "*.scala")
VLIST = $(BUILD_DIR)/generate/filelist.f
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(ISA).run

# Generate ARCHIVES from Verilog sources
VERILATOR_DIR = $(BUILD_DIR)/verilator
VERILATOR_CXXFLAGS += --cc --build --trace-fst --threads 4 --prefix Vtop --Mdir $(VERILATOR_DIR)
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
$(BIN): $(RTL_ARCHIVES) $(OBJS)
	@echo + LINK "->" $(shell realpath $@ --relative-to .)
	@g++ -pthread -o $@ $(OBJS) -L$(VERILATOR_DIR) -lVtop -lverilated -lz $(CXXFLAGS)
$(BUILD_DIR)/%.o: $(NPC_HOME)/%.c
	@mkdir -p $(dir $@) && echo + CC $<
	@g++ $(CXXFLAGS) -c -o $@ $(realpath $<)
$(BUILD_DIR)/%.o: $(NPC_HOME)/%.cpp
	@mkdir -p $(dir $@) && echo + CXX $<
	@g++ $(CXXFLAGS) -c -o $@ $(realpath $<)

all: $(BIN)

rtl: $(VLIST)

verilate: $(RTL_ARCHIVES)

run: $(BIN)
	@rm -f $(BUILD_DIR)/waveform.fst
	$^ $(IMAGE)
	$(call git_commit, "sim RTL")

bear:
	-rm -rf $(BUILD_DIR)/testbench
	@bear --output $(BUILD_DIR)/compile_commands.json -- make
clean:
	-rm -rf $(BUILD_DIR) out

.PHONY: all run clean bear rtl
