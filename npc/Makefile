# Makefile for NPC RTL simulation using Verilator
IMAGE ?= $(NPC_HOME)/test/image/image.s
BUILD_DIR = $(NPC_HOME)/build
RTL_DIR = $(NPC_HOME)/rtl
TEST_DIR = $(NPC_HOME)/test
BIN = $(BUILD_DIR)/npc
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
VERILATOR_CFLAGS += --cc --trace-fst --threads 4 --prefix Vtop --Mdir $(OBJ_DIR)
OBJ_DIR = $(BUILD_DIR)/obj_dir
STAMP = $(BUILD_DIR)/verilog.stamp # Stamp file for Verilog generation
all:$(STAMP)
# Generate Verilog from Chisel sources
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i rtl.run

# Generate CSRCS from Verilog sources
$(STAMP): $(VLIST)
	@$(VERILATOR) $(VERILATOR_CFLAGS) \
        $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST))) \
        $(shell find $(abspath $(RTL_DIR)/resources/) -name "*.v" -or -name "*.sv")
	@touch $@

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

# 如果想让 verilog 只在 $(VLIST) 更新时执行，可以改为：
# verilog: $(VLIST)
# 	@touch $(BUILD_DIR)/verilog.stamp
# 	@$(VERILATOR) ...
# 
# verilog.stamp: $(VLIST)
# 	@$(VERILATOR) ...

-include ../Makefile
