# =============================================================================
# RTL 与 Verilator 后端
#
# 负责从 Chisel 产物和外设 filelist 收集完整 RTL，选择真实 RTL 顶层，
# 调用 Verilator 生成固定前缀的 Vtop，并构建 PIC 静态库。
# =============================================================================

# -----------------------------------------------------------------------------
# RTL 输入及增量依赖
# -----------------------------------------------------------------------------
# ysyxSoCFull.v 同时包含 ysyxSoCTop 与 ysyxSoCFull。--top-module 决定本次
# 保留哪个顶层，因此无需为两种模式维护两份聚合 RTL 文件。
SOC_RTL := $(YSYXSOC_HOME)/build/ysyxSoCFull.v

$(SOC_RTL):
	$(MAKE) -C $(YSYXSOC_HOME) verilog
RTL_FILELISTS := filelists/core_rtl.f filelists/perip_rtl.f

# 核心 RTL 通过 Verilator 的 filelist/-y 机制解析；递归枚举仅用于 Make
# 增量依赖。外设 filelist 中残留的通配符则由 Make 在此展开为真实文件。
CORE_FILELIST := filelists/core_rtl.f
CORE_RTL_DEPS := $(sort $(shell find "$(RISCV_CORE_HOME)/rtl" -type f \
	\( -name '*.sv' -o -name '*.svh' -o -name '*.v' -o -name '*.vh' \)))
PERIP_RTL := $(foreach path,$(shell sed \
	-e 's|@YSYXSOC_HOME@|$(YSYXSOC_HOME)|g' -e 's|#.*||' \
	filelists/perip_rtl.f),$(if $(findstring *,$(path)),$(wildcard $(path)),$(path)))
RTL_SRCS := $(PERIP_RTL) $(SOC_RTL)
RTL_DEPS := $(CORE_RTL_DEPS) $(PERIP_RTL) $(SOC_RTL) $(RTL_FILELISTS)
RTL_ABS_SRCS := $(foreach source,$(RTL_SRCS),$(abspath $(source)))

# -----------------------------------------------------------------------------
# Verilator 生成产物
# -----------------------------------------------------------------------------
# --prefix Vtop 固定 C++ 类名和生成文件名；RTL_TOP 只改变内部 RTL 层次。
# libVtop.a 保存生成模型，libverilated.a 保存 Verilator 运行时。
VERILATED_MODEL_LIB := $(VERILATOR_DIR)/libVtop.a
VERILATED_RUNTIME_LIB := $(VERILATOR_DIR)/libverilated.a
VERILATED_LIBS := $(VERILATED_MODEL_LIB) $(VERILATED_RUNTIME_LIB)

VERILATOR_INCLUDE_FLAGS := \
	-I$(abspath $(RISCV_CORE_HOME)/rtl) \
	-I$(abspath $(YSYXSOC_HOME)/perip/spi/rtl) \
	-I$(abspath $(YSYXSOC_HOME)/perip/uart16550/rtl)

# 这些告警来自聚合 RTL 的命名、未连接端口或行为模型结构，不影响当前
# runner 语义。保持其余 Verilator 诊断开启。
VERILATOR_WARNING_FLAGS := \
	-Wno-fatal \
	-Wno-DECLFILENAME \
	-Wno-PINCONNECTEMPTY \
	-Wno-STMTDLY \
	-Wno-TIMESCALEMOD \
	-Wno-UNOPTFLAT \
	-Wno-UNUSEDSIGNAL
FAST_FLASH ?= 1
ifeq ($(filter $(FAST_FLASH),0 1),)
$(error FAST_FLASH must be 0 or 1)
endif

VERILATOR_COMMON_FLAGS := $(if $(filter 1,$(FAST_FLASH)),-DFAST_FLASH) -DRISCV_CORE_RVE=$(if $(filter y,$(CONFIG_RVE)),1,0) \
	--sv \
	--no-timing \
	--autoflush \
	--top-module $(RTL_TOP) \
	--prefix Vtop \
	-f $(abspath $(CORE_FILELIST)) \
	$(VERILATOR_WARNING_FLAGS) \
	$(VERILATOR_INCLUDE_FLAGS)
VERILATOR_FLAGS := \
	--cc \
	$(VERILATOR_COMMON_FLAGS) \
	--Mdir $(abspath $(VERILATOR_DIR)) \
	-CFLAGS "-fPIC"

# 波形在编译期启用。对应宏只影响 VerilatorBackend，链接依赖也在此处
# 追加，以确保配置指纹能够覆盖完整差异。
ifeq ($(WAVE),1)
VERILATOR_FLAGS += --trace-fst --trace-structs --trace-max-array 32
override CPPFLAGS += -DYSYX_SOC_WAVE
override LDLIBS += -llz4 -lz
endif

.PHONY: lint ysyxsoc

# lint 使用与正式构建相同的顶层、filelist 和告警策略，但不生成 C++。
lint: $(RTL_DEPS)
	$(VERILATOR) --lint-only $(VERILATOR_COMMON_FLAGS) $(RTL_ABS_SRCS)

ysyxsoc:
	$(MAKE) -C $(YSYXSOC_HOME) verilog

# grouped target 表明两个静态库由同一次 Verilator 生成流程共同产生。
# BUILD_CONFIG_STAMP 使用二次展开，保证配置清理先于并行生成任务完成。
$(VERILATED_MODEL_LIB) $(VERILATED_RUNTIME_LIB) &: \
		$(RTL_DEPS) $$(BUILD_CONFIG_STAMP) $(MAKE_FRAGMENTS)
	@echo + VERILATE $(RTL_TOP) AS Vtop
	@mkdir -p $(VERILATOR_DIR)
	$(VERILATOR) $(VERILATOR_FLAGS) $(RTL_ABS_SRCS)
	$(MAKE) -C $(VERILATOR_DIR) -f Vtop.mk -f $(RISCV_CORE_HOME)/tools/verilated-libs.mk \
		$(notdir $(VERILATED_MODEL_LIB)) $(notdir $(VERILATED_RUNTIME_LIB))
	@touch $(VERILATED_LIBS)
