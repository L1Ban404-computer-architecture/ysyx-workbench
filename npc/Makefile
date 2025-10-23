# Makefile for NPC RTL simulation using Verilator

IMAGE ?= $(NPC_HOME)/test/image/image.s
BUILD_DIR = $(NPC_HOME)/build
RTL_DIR = $(NPC_HOME)/rtl
TEST_DIR = $(NPC_HOME)/test
$(shell mkdir -p $(BUILD_DIR))

# Scala source files for Chiesel compilation
SCALASRCS = $(shell find $(abspath $(RTL_DIR)/src/) -name "*.scala")
VLIST = $(BUILD_DIR)/generate/filelist.f

# C/C++ source files for testbench
CSRCS = $(shell find $(abspath $(TEST_DIR)/) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CFLAGS += -MMD -O3
INC_PATH += -I$(abspath $(SRC_DIR)/include/)

# Verilator settings
VERILATOR = verilator
VERILATOR_CFLAGS += --cc --trace-fst --prefix Vtop --Mdir $(OBJ_DIR) 
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/npc

# Generate Verilog from Chisel sources
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	mkdir -p $(BUILD_DIR)
	MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i rtl.run

# Generate CSRCS from Verilog sources
verilog: $(VLIST)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
        $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST))) \
        $(shell find $(abspath $(RTL_DIR)/resources/) -name "*.v" -or -name "*.sv")

# $(BIN): $(VLIST) $(CSRCS)
# 	VSRCS += $(shell find $(abspath $(RTL_DIR)/resources/) -name "*.v" -or -name "*.sv")
# 	$(VERILATOR) $(VERILATOR_CFLAGS) \
# 		$(VSRCS) $(CSRCS) \
# 		$(addprefix -CFLAGS , $(CFLAGS))\
# 		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))\
# 		--trace-fst --prefix Vtop



clean:
	-rm -rf $(BUILD_DIR) out

run: $(BIN)
	@rm -f $(BUILD_DIR)/waveform.fst
	$^ $(IMAGE)
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!

.PHONY: test verilog clean sim run

-include ../Makefile
