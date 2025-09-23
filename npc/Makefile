PRJ = Core
BUILD_DIR = ./build

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc  \
				-O3 --x-assign fast --x-initial fast --noassert
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(PRJ)
VSRCS = $(addprefix ./build/generate/,$(shell cat ./build/generate/filelist.f))
CSRCS = $(shell find $(abspath ./src/c/) -name "*.c" -or -name "*.cc" -or -name "*.cpp")

$(BIN): $(VSRCS) $(CSRCS)
	$(call verilog)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(PRJ) $^ \
		$(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))\
		--trace-fst --prefix Vtop

default: $(BIN)
	ctags -R --append=yes .

verilog:
	$(call git_commit, "generate verilog")
	mkdir -p $(BUILD_DIR)
	mill -i $(PRJ).run
test:
	mill -i $(PRJ).test

clean:
	-rm -rf $(BUILD_DIR) out

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Write this Makefile by yourself."

.PHONY: test verilog clean sim

-include ../Makefile
