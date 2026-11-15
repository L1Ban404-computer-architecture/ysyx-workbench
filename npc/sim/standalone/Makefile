include ../../../scripts/platform.mk
.DEFAULT_GOAL := build

# 宿主工具。VERILATOR_ROOT 默认从 Verilator 自身查询，也允许外部显式覆盖。
CXX ?= g++
VERILATOR ?= verilator

# 所有生成物集中在 build/；最终交付物保持为 runner 约定的 npc.so。
BUILD_DIR := $(YSYX_HOME)/npc/build/$(PLATFORM)/standalone
OBJ_DIR := $(BUILD_DIR)/obj
VERILATOR_DIR := $(BUILD_DIR)/verilated
TARGET := $(BUILD_DIR)/npc.so
# runner 同时提供稳定 C ABI 和当前平台契约。本项目只检查这些输入是否存在，
# 不声明生成规则，也不会修改相邻的 riscv-runner 仓库。
RUNNER_HOME := $(YSYX_HOME)/riscv-runner
RUNNER_API_INCLUDE := $(RUNNER_HOME)/api/include
RUNNER_API_GENERATED := $(CONTRACT_DIR)
RUNNER_SIM_API := $(RUNNER_API_INCLUDE)/riscv_sim_api.h
RUNNER_CONTRACT := $(RUNNER_API_GENERATED)/rv_contract.h
RUNNER_CONTRACT_MAKEFILE := $(RUNNER_API_GENERATED)/rv_contract.mk
RUNNER_REQUIRED_FILES := \
	$(RUNNER_SIM_API) \
	$(RUNNER_CONTRACT) \
	$(RUNNER_CONTRACT_MAKEFILE)
RUNNER_MISSING_FILES := \
	$(filter-out $(wildcard $(RUNNER_REQUIRED_FILES)),$(RUNNER_REQUIRED_FILES))

-include $(RUNNER_CONTRACT_MAKEFILE)

# VGA 或 PS/2 契约启用时，SDL2 是宿主设备前端的必需依赖。clean 不编译
# 任何目标，不应因当前机器没有开发包而无法清理旧产物。
SDL2_CPPFLAGS :=
SDL2_LDLIBS :=
ifneq ($(filter y,$(CONFIG_HAS_DEVICE_VGA) $(CONFIG_HAS_DEVICE_PS2)),)
ifneq ($(MAKECMDGOALS),clean)
SDL2_CONFIG ?= sdl2-config
ifeq ($(shell command -v $(SDL2_CONFIG) 2>/dev/null),)
$(error VGA/PS2 device support requires sdl2-config and the SDL2 development package)
endif
SDL2_CPPFLAGS := $(shell $(SDL2_CONFIG) --cflags)
SDL2_LDLIBS := $(shell $(SDL2_CONFIG) --libs)
override CPPFLAGS += $(SDL2_CPPFLAGS)
override LDLIBS += $(SDL2_LDLIBS)
endif
endif

# 处理器源码必须由 shell 环境提供绝对路径；同时导出给 Verilator，使 filelist
# 可以使用同一个变量，不依赖 mini-soc 与 riscv-core 的相对目录关系。
RISCV_CORE_HOME := $(YSYX_HOME)/npc
ifndef RISCV_CORE_HOME
$(error RISCV_CORE_HOME is not set; source ~/.zsh/env.zsh before building)
endif
ifeq ($(filter /%,$(RISCV_CORE_HOME)),)
$(error RISCV_CORE_HOME must be an absolute path: $(RISCV_CORE_HOME))
endif
ifeq ($(wildcard $(RISCV_CORE_HOME)/rtl),)
$(error RISCV_CORE_HOME does not contain an rtl directory: $(RISCV_CORE_HOME))
endif
export RISCV_CORE_HOME

# 核心 filelist 通过 -y 目录交给 Verilator 按模块名解析；这里递归枚举仅用于
# Make 的增量构建依赖，不参与编译命令，也无需在新增模块时维护文件清单。
CORE_FILELIST := filelists/riscv-core.f
TOP_MODULE := riscv_core_sim
CORE_RTL_DEPS := $(sort $(shell find "$(RISCV_CORE_HOME)/rtl" -type f \
	\( -name '*.sv' -o -name '*.svh' -o -name '*.v' -o -name '*.vh' \)))

# 递归发现分层的 C++ 包装源码，自动依赖文件用于跟踪头文件变化。
WRAPPER_SRCS := $(sort $(shell find src -type f -name '*.cpp'))
WRAPPER_OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/src/%.o,$(WRAPPER_SRCS))
WRAPPER_DEPS := $(WRAPPER_OBJS:.o=.d)

# Verilator 生成核心模型库和 runtime 库；二者均以 PIC 形式链接进动态库。
VERILATOR_ROOT ?= \
	$(shell $(VERILATOR) -V | sed -n 's/.*VERILATOR_ROOT *= *//p' | tail -1)
VERILATOR_INCLUDE := $(VERILATOR_ROOT)/include
VERILATED_MODEL_LIB := $(VERILATOR_DIR)/libVtop.a
VERILATED_RUNTIME_LIB := $(VERILATOR_DIR)/libverilated.a
VERILATED_LIBS := $(VERILATED_MODEL_LIB) $(VERILATED_RUNTIME_LIB)

# 所有项目 C++ 目标共用 GNU C++20 和零告警基线；生产源码另需依赖跟踪、
# PIC 和默认隐藏可见性。调用者仍可追加优化、诊断或链接参数，且这些
# 参数会进入后续配置指纹。
COMMON_CXXFLAGS := -std=gnu++20 -Wall -Wextra -Werror
override CPPFLAGS += \
	-Isrc \
	-I$(RUNNER_API_INCLUDE) \
	-I$(RUNNER_API_GENERATED) \
	-I$(VERILATOR_DIR) \
	-isystem $(VERILATOR_INCLUDE) \
	-isystem $(VERILATOR_INCLUDE)/vltstd
CXXFLAGS ?= -O2 -g
override CXXFLAGS += $(COMMON_CXXFLAGS) -MMD -MP -fPIC -fvisibility=hidden
EXPORT_MAP := src/api/runner_api.map
override LDFLAGS += -shared -Wl,--version-script=$(EXPORT_MAP)

# WAVE 为空时关闭波形；WAVE=1 固定启用 FST trace。
WAVE ?=
ifneq ($(strip $(WAVE)),)
ifneq ($(strip $(WAVE)),1)
$(error unsupported WAVE='$(WAVE)', expected empty or 1)
endif
endif

# lint 与模型生成共用核心顶层、filelist 和必要的告警策略。
VERILATOR_COMMON_FLAGS := -DRISCV_CORE_RVE=$(if $(filter y,$(CONFIG_RVE)),1,0) \
	--sv \
	-Wno-UNOPTFLAT \
	--top-module $(TOP_MODULE) \
	--prefix Vtop \
	-f $(abspath $(CORE_FILELIST))
VERILATOR_FLAGS := \
	--cc \
	$(VERILATOR_COMMON_FLAGS) \
	--Mdir $(VERILATOR_DIR) \
	-CFLAGS "-fPIC"

ifeq ($(WAVE),1)
VERILATOR_FLAGS += --trace-fst --trace-structs --trace-max-array 32
override CPPFLAGS += -DMINI_SOC_WAVE
override LDLIBS += -llz4 -lz
endif

# 构建配置由所有会改变产物的命令行参数、工具版本和 runner 头文件内容决定。
# 配置未变化时标记文件保持不动；配置变化时新标记触发一次完整重建。
VERILATOR_VERSION := $(shell $(VERILATOR) --version 2>/dev/null)
CXX_VERSION := $(shell $(CXX) --version 2>/dev/null | head -1)
BUILD_CONFIG_HASH := $(shell \
	{ \
		printf '%s\n' \
			'WAVE=$(WAVE)' \
			'RISCV_CORE_HOME=$(RISCV_CORE_HOME)' \
			'CXX=$(CXX)' \
			'CXX_VERSION=$(CXX_VERSION)' \
			'VERILATOR=$(VERILATOR)' \
			'VERILATOR_VERSION=$(VERILATOR_VERSION)' \
			'CPPFLAGS=$(CPPFLAGS)' \
			'CXXFLAGS=$(CXXFLAGS)' \
			'LDFLAGS=$(LDFLAGS)' \
			'LDLIBS=$(LDLIBS)' \
			'VERILATOR_FLAGS=$(VERILATOR_FLAGS)'; \
		sha256sum $(RUNNER_REQUIRED_FILES); \
	} | sha256sum | cut -d' ' -f1)
BUILD_CONFIG_STAMP := $(BUILD_DIR)/.build-config-$(BUILD_CONFIG_HASH)

.PHONY: build clean lint

build: $(TARGET)

lint: $(CORE_FILELIST) $(CORE_RTL_DEPS)
	$(VERILATOR) --lint-only $(VERILATOR_COMMON_FLAGS)

# 新配置对应一个此前不存在的标记。只在配置指纹变化时清理旧中间产物，因而
# 同一配置重复 make 不会触发 Verilator 或 C++ 重编译。
$(BUILD_CONFIG_STAMP):
	@mkdir -p $(BUILD_DIR)
	@rm -rf $(OBJ_DIR) $(VERILATOR_DIR)
	@rm -f $(BUILD_DIR)/.build-config-*
	@touch $@

# GNU Make grouped target 表示两个静态库由同一次 Verilator 流程共同生成。
# 最后的 touch 确认外层目标已完成，避免 Verilator 判定内容未变时重复执行规则。
$(VERILATED_MODEL_LIB) $(VERILATED_RUNTIME_LIB) &: \
		$(CORE_FILELIST) $(CORE_RTL_DEPS) $(BUILD_CONFIG_STAMP) Makefile
	@echo + VERILATE $(TOP_MODULE)
	@mkdir -p $(VERILATOR_DIR)
	$(VERILATOR) $(VERILATOR_FLAGS)
	@$(MAKE) -C $(VERILATOR_DIR) -f Vtop.mk \
		$(notdir $(VERILATED_MODEL_LIB)) $(notdir $(VERILATED_RUNTIME_LIB))
	@touch $(VERILATED_LIBS)

# 模型库确保 Vtop.h 在首次编译前生成；其余头文件依赖由 -MMD -MP
# 自动记录在 .d 文件中，无需在模式规则中重复维护。
$(OBJ_DIR)/src/%.o: src/%.cpp \
		$(VERILATED_MODEL_LIB) $(BUILD_CONFIG_STAMP) Makefile
	@echo + CXX $<
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

# 只导出显式标记为 default visibility 的 runner C ABI，其余符号保持隐藏。
$(TARGET): $(WRAPPER_OBJS) $(VERILATED_LIBS) $(BUILD_CONFIG_STAMP) \
		$(EXPORT_MAP) Makefile
	@echo + LD $@
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) -o $@ $(WRAPPER_OBJS) $(VERILATED_LIBS) $(LDLIBS)

clean:
	-rm -rf $(BUILD_DIR)

-include $(WRAPPER_DEPS)
