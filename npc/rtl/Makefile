# 提供 RTL 导出、静态检查、时序分析和 Icarus 仿真入口。
.DEFAULT_GOAL := verilog

include ../mk/config.mk ../mk/rtl-sources.mk
include $(WORKBENCH)/Makefile

CORE_TOP := $(STUID)
CORE_TOP_FILE := top/$(CORE_TOP).sv
CORE_VERILOG := $(BUILD_DIR)/rtl/$(ISA)/$(CORE_TOP).v
RTL_MAKEFILES := $(MAKEFILE_LIST)
SV2V_ARCHIVE := $(BUILD_DIR)/tools/sv2v-Linux.zip
SV2V_LOCAL := $(BUILD_DIR)/tools/sv2v-Linux/sv2v
# 优先使用系统中的 sv2v，缺失时使用构建目录里的下载副本。
SV2V ?= $(or $(shell command -v sv2v),$(SV2V_LOCAL))

verilog: $(CORE_VERILOG)
	@cp $< $(BUILD_DIR)/$(CORE_TOP).v

# 使用 SYNTHESIS 宏排除仅用于仿真的调试逻辑，再转换为 Verilog。
$(CORE_VERILOG): $(SHARED_RTL_FILES) $(CORE_TOP_FILE) $(filter $(SV2V_LOCAL),$(SV2V)) $(RTL_MAKEFILES)
	@mkdir -p $(@D)
	@$(SV2V) -DSYNTHESIS $(RTL_FLAGS) --top=$(CORE_TOP) --write=$@ $(RTL_SOURCES) $(CORE_TOP_FILE)

$(SV2V_LOCAL): $(SV2V_ARCHIVE)
	@$(PYTHON) -m zipfile -e $< $(dir $<)
	@chmod +x $@

$(SV2V_ARCHIVE):
	@mkdir -p $(@D)
	@curl -fsSL https://github.com/zachjs/sv2v/releases/download/v0.0.13/sv2v-Linux.zip -o $@

lint:
	@$(VERILATOR) --lint-only --sv -DSYNTHESIS $(RTL_FLAGS) \
		--top-module $(CORE_TOP) $(RTL_SOURCES) $(CORE_TOP_FILE)

PDK ?= nangate45
CLK_FREQ_MHZ ?= 500
STA_HOME := $(WORKBENCH)/yosys-sta
STA_OUT := $(BUILD_DIR)/perf/$(ISA)/$(PDK)
STA_RESULT_PREFIX := $(STA_OUT)/$(CORE_TOP)-$(CLK_FREQ_MHZ)MHz/$(CORE_TOP)
STA_FILES := $(addprefix $(STA_RESULT_PREFIX),.netlist.syn.v .netlist.fixed.v .rpt)
SDC_FILE ?= $(STA_HOME)/scripts/default.sdc
STA_SDC := $(call npc_paths,$(SDC_FILE))

perf: $(STA_FILES)

# 综合与时序流程一次生成网表和时序报告。
$(STA_FILES) &: $(CORE_VERILOG) $(STA_HOME)/Makefile $(wildcard $(STA_HOME)/scripts/*.tcl) $(STA_HOME)/scripts/pdk/$(PDK).tcl $(STA_SDC)
	@$(MAKE) -C $(STA_HOME) sta DESIGN=$(CORE_TOP) PDK=$(PDK) \
		CLK_FREQ_MHZ=$(CLK_FREQ_MHZ) CLK_PORT_NAME=clock SDC_FILE="$(STA_SDC)" \
		RTL_FILES="$(CORE_VERILOG)" O="$(STA_OUT)"

sim-iverilog: $(CORE_VERILOG)
# 网表仿真需要传入网表和对应的工艺单元行为模型。
sim-iverilog-netlist: $(call npc_paths,$(NETLIST) $(CELLS))

sim-iverilog sim-iverilog-netlist:
	@$(MAKE) -C ../iverilog run SIM_NAME=$@ RTL_FILES="$^"

.PHONY: verilog lint perf sim-iverilog sim-iverilog-netlist
