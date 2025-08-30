TOPNAME = ex7_new
NXDC_FILES = constr/$(TOPNAME).nxdc
INC_PATH ?=

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc  \
				-O3 --x-assign fast --x-initial fast --noassert

BUILD_DIR = ./build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(TOPNAME)

default: $(BIN) filelist
	ctags -R --append=yes .

$(shell mkdir -p $(BUILD_DIR))

# constraint file
SRC_AUTO_BIND = $(abspath $(BUILD_DIR)/auto_bind.cpp)
$(SRC_AUTO_BIND): $(NXDC_FILES)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@

# project source
VSRCS = $(shell find $(abspath ./vsrc) -name "*.v")
VSRCS := $(filter-out $(abspath ./vsrc)/ex%.v, $(VSRCS))
VSRCS += $(abspath ./vsrc)/$(TOPNAME).v

CSRCS = $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CSRCS := $(filter-out $(abspath ./csrc)/main%.cpp, $(CSRCS))
CSRCS += $(abspath ./csrc)/main_$(TOPNAME).cpp

CSRCS += $(SRC_AUTO_BIND)

# rules for NVBoard
include $(NVBOARD_HOME)/scripts/nvboard.mk

# rules for verilator
INCFLAGS = $(addprefix -I, $(INC_PATH))
CXXFLAGS += $(INCFLAGS) -DTOP_NAME="\"Vtop\""

$(BIN): $(VSRCS) $(CSRCS) $(NVBOARD_ARCHIVE)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $^ \
		$(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))\
		--trace-fst --prefix Vtop

filelist: $(VSRCS)
	@echo $(VSRCS) > $(BUILD_DIR)/filelist.vc

all: default

run: $(BIN)
	@rm -f $(BUILD_DIR)/waveform.fst
	@$^
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!


wave: run
	@if [ -f $(BUILD_DIR)/waveform.fst ]; then \
		gtkwave $(BUILD_DIR)/waveform.fst; \
	fi

clean:
	rm -rf $(BUILD_DIR)

.PHONY: default all clean run sim


# 生成时序分析结果
O = $(BUILD_DIR)/result
DESIGN = $(TOPNAME)
SDC_FILE = constr/default.sdc
RTL_FILES = $(VSRCS)
export CLK_FREQ_MHZ = 1000
export CLK_PORT_NAME = ps2_clk

include $(YOSYS_STA_HOME)/Makefile
-include ../Makefile