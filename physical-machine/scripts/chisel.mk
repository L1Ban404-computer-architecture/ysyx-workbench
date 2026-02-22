# Makefile for NPC RTL simulation using Verilator
ISA ?= riscv32e
BUILD_DIR = $(NPC_HOME)/build
$(shell mkdir -p $(BUILD_DIR))

RTL_DIR = $(NPC_HOME)/rtl
VERILATOR_DIR = $(BUILD_DIR)/verilator
SCALASRCS = $(shell find $(abspath $(RTL_DIR)/src/) -name "*.scala")
VLIST = $(BUILD_DIR)/generate/filelist.f

ifdef CONFIG_YSYXSOC
TARGET = Soc
VERILATOR_CXXFLAGS += $(call remove_quote,$(CONFIG_CC_OPT))
VERILATOR_CXXFLAGS += $(if $(CONFIG_WAVE_OUTPUT), --trace-fst --trace-threads 2)
VERILATOR_CXXFLAGS += -O2 --cc -j --build --autoflush
VERILATOR_CXXFLAGS += --prefix Vtop --Mdir $(VERILATOR_DIR)
VERILATOR_CXXFLAGS += --timescale "1ns/1ns" --no-timing --top-module ysyxSoCFull
VERILATOR_CXXFLAGS += -I$(abspath $(SOC_HOME)/perip/uart16550/rtl) -I$(abspath $(SOC_HOME)/perip/spi/rtl)
VSRCS += $(shell find $(abspath $(SOC_HOME)/perip/) -type f \( -name "*.v" -o -name "*.sv" \))
VSRCS += $(SOC_HOME)/build/ysyxSoCFull.v
else
TARGET = Core
VERILATOR_CXXFLAGS = --cc --build --trace-fst --prefix Vtop --Mdir $(VERILATOR_DIR)
endif


# Generate VSRC from Chisel sources
ifdef CONFIG_YSYXSOC
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	$(MAKE) -C $(SOC_HOME)
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(ISA).runMain $(TARGET)
else
$(VLIST):$(SCALASRCS)
	$(call git_commit, "generate verilog")
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out mill -i $(ISA).runMain $(TARGET)
endif

# Generate ARCHIVES from Verilog sources
$(VERILATOR_DIR)/libVtop.a: $(VLIST) $(VSRCS)
	@verilator $(VERILATOR_CXXFLAGS)\
	    $(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))\
	    $(VSRCS)

rtl: $(VLIST)

verilate: $(VERILATOR_DIR)/libVtop.a

# Static Timing Analysis
STA_DESIGN = perf
STA_SDC_FILE = $(YOSYS_STA_HOME)/scripts/default.sdc
STA_RTL_DIR = $(NPC_HOME)/build/generate
STA_RTL_FILES = $(shell find $(STA_RTL_DIR) -name "*.v" -o -name "*.sv")
STA_OUTPUT_DIR = $(NPC_HOME)/build/result
STA_CLK_FREQ_MHZ ?= 5000
STA_CLK_PORT_NAME ?= clock

perf-rtl:
	@MILL_OUTPUT_DIR=$(BUILD_DIR)/out \
	 CONFIG_PERF=1 \
	 mill -i $(ISA).runMain Perf
perf-sta: perf-rtl
	@$(MAKE) -C $(YOSYS_STA_HOME) sta \
		DESIGN=$(STA_DESIGN) \
		SDC_FILE=$(STA_SDC_FILE) \
		CLK_FREQ_MHZ=$(STA_CLK_FREQ_MHZ) \
		CLK_PORT_NAME=$(STA_CLK_PORT_NAME) \
		O=$(STA_OUTPUT_DIR) \
		RTL_FILES="$(addprefix $(BUILD_DIR)/generate/,$(shell cat $(VLIST)))"
perf-bench:
	@$(MAKE) -C $(YSYX_HOME)/am-kernels/benchmarks/microbench \
		ARCH=riscv32e-ysyxsoc mainargs=train run -B

perf: perf-rtl perf-sta perf-bench

.PHONY: rtl verilate sta perf-rtl perf-sta perf
