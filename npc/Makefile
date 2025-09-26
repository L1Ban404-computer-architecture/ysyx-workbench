PRJ = cpu
TEST_FILE ?= ./$(PRJ)/test/image.s
BUILD_DIR = ./build
VLIST = $(BUILD_DIR)/generate/filelist.f
VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc  \
				-O3 --x-assign fast --x-initial fast --noassert
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(PRJ)
SCALASRCS = $(shell find $(abspath ./$(PRJ)/src/) -name "*.scala")
VSRCS = $(addprefix ./build/generate/,$(shell cat ./build/generate/filelist.f))
VSRCS += $(shell find $(abspath ./$(PRJ)/resources/) -name "*.v" -or -name "*.sv")
CSRCS = $(shell find $(abspath ./$(PRJ)/test/) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CXXFLAGS += -MMD -O3 

$(BIN): $(VLIST) $(CSRCS) $(VSRCS)
	@rm -rf $(OBJ_DIR)
	bear --output build/compile_commands.json --\
		$(VERILATOR) $(VERILATOR_CFLAGS) \
		$(VSRCS) $(CSRCS) \
		$(addprefix -CFLAGS , $(CXXFLAGS))\
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))\
		--trace-fst --prefix Vtop

$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	mkdir -p $(BUILD_DIR)
	MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(PRJ).run

test:
	MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(PRJ).test

clean:
	-rm -rf $(BUILD_DIR) out

run: $(BIN)
	@rm -f $(BUILD_DIR)/waveform.fst
	$^ $(TEST_FILE)
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!

.PHONY: test verilog clean sim run

-include ../Makefile
