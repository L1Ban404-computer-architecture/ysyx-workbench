YSYX_HOME := $(abspath ../..)
ISA ?= riscv32e
ifeq ($(filter $(ISA),riscv32e riscv32),)
$(error ISA must be riscv32e or riscv32)
endif
RVE := $(if $(filter riscv32e,$(ISA)),1,0)
override CPPFLAGS += -DCONFIG_XLEN=32 -DCONFIG_RVE=$(RVE) -DCONFIG_GPR_COUNT=$(if $(filter 1,$(RVE)),16,32)
# =============================================================================
# 公共配置
#
# 本模块只定义所有构建模式共享的工具、路径、参数校验和 C++ 基础选项。
# 后续 mk 文件可以追加 CPPFLAGS/CXXFLAGS/LDLIBS，但不应重新解释用户参数。
# =============================================================================

# -----------------------------------------------------------------------------
# 外部工具与相邻工程
# -----------------------------------------------------------------------------
CXX ?= g++
VERILATOR ?= verilator

# RISCV_CORE_HOME 需要传给 ysyxSoC 的 RTL/filelist 流程，因此转为绝对路径
# 后导出；其余路径只由当前 Make 进程使用。
RISCV_CORE_HOME := $(abspath ../riscv-core)
override RISCV_CORE_HOME := $(abspath $(RISCV_CORE_HOME))
export RISCV_CORE_HOME
RUNNER_HOME := $(YSYX_HOME)/riscv-runner
YSYXSOC_HOME := $(YSYX_HOME)/ysyxSoC
NVBOARD_HOME := $(YSYX_HOME)/nvboard

# -----------------------------------------------------------------------------
# 用户可选构建模式
# -----------------------------------------------------------------------------
# WAVE 为空时不编译波形支持；WAVE=1 固定启用 FST，并进入配置指纹。
WAVE ?=
ifneq ($(strip $(WAVE)),)
ifneq ($(strip $(WAVE)),1)
$(error unsupported WAVE='$(WAVE)', expected empty or 1)
endif
endif

# NVBoard 需要直接访问 externalPins，因此 Verilator 始终选择完整 SoC 顶层。
# Chisel 生成流程仍可使用 ysyxSoCTop 作为聚合 RTL 的 elaboration 包装。
RTL_TOP := ysyxSoCFull

# -----------------------------------------------------------------------------
# 本地构建目录
# -----------------------------------------------------------------------------
# 所有可再生文件均位于 build/。源码对象保留原目录层级，便于从报错路径
# 直接定位所属子系统；自动生成的 C++ 则统一放在 build/generated/。
BUILD_DIR := $(CURDIR)/build/$(ISA)
OBJ_DIR := $(BUILD_DIR)/obj
GENERATED_DIR := $(BUILD_DIR)/generated
VERILATOR_DIR := $(BUILD_DIR)/verilated
TARGET := $(BUILD_DIR)/ysyxsoc.so

# -----------------------------------------------------------------------------
# runner ABI 与平台契约
# -----------------------------------------------------------------------------
# riscv_sim_api.h 定义稳定 C ABI，rv_contract.h 描述当前平台地址和能力。
# 缺少任一文件时在解析阶段立即失败，避免稍后出现含义不明的编译错误。
RUNNER_API_INCLUDE := $(RUNNER_HOME)/api/include

RUNNER_SIM_API := $(RUNNER_API_INCLUDE)/riscv_sim_api.h
RUNNER_REQUIRED_FILES := $(RUNNER_SIM_API) $(wildcard src/model/*.h)

# Verilator 与 C++ 公共编译选项
# -----------------------------------------------------------------------------
# 自动查询当前 Verilator 安装目录。生成头属于系统/第三方代码，使用
# -isystem 避免其告警被本项目的 -Werror 提升为错误。
VERILATOR_ROOT ?= \
	$(shell $(VERILATOR) -V | sed -n 's/.*VERILATOR_ROOT *= *//p' | tail -1)
VERILATOR_INCLUDE := $(VERILATOR_ROOT)/include

COMMON_CXXFLAGS := -std=gnu++20 -Wall -Wextra -Werror
override CPPFLAGS += \
	-Isrc \
	-I$(RUNNER_API_INCLUDE) \
	-I$(VERILATOR_DIR) \
	-isystem $(VERILATOR_INCLUDE) \
	-isystem $(VERILATOR_INCLUDE)/vltstd
CXXFLAGS ?= -O2 -g
override CXXFLAGS += $(COMMON_CXXFLAGS) -MMD -MP -fPIC -fvisibility=hidden

# 动态库默认隐藏内部符号，并由版本脚本精确开放九个 runner ABI 入口。
# --no-undefined 使缺失的 DPI、NVBoard 或 SDL 符号在链接时立即暴露。
EXPORT_MAP := src/api/runner_api.map
override LDFLAGS += -shared -Wl,--no-undefined \
	-Wl,--exclude-libs,ALL -Wl,--version-script=$(EXPORT_MAP)
override LDLIBS += -pthread

# -----------------------------------------------------------------------------
# 项目 C++ 源文件
# -----------------------------------------------------------------------------
# 显式列出公共层次，避免新增临时 .cpp 时被通配符静默编入动态库。
# NVBoard 前端由 mk/nvboard.mk 追加。
SOC_CPP_SRCS := \
	src/api/runner_api.cpp \
	src/model/model.cpp \
	src/verilator/backend.cpp \
	src/verilator/performance_report.cpp \
	src/verilator/probe.cpp

LINK_DEPS :=
EXTRA_OBJS :=
EXTRA_DEPS :=

# 所有 Make 模块既参与普通依赖，也参与配置哈希。修改任一规则都会触发
# 可靠重建，而不会继续复用按旧规则生成的对象。
MAKE_FRAGMENTS := Makefile $(sort $(wildcard mk/*.mk)) $(RISCV_CORE_HOME)/tools/verilated-libs.mk

# mk/verilator.mk 与 mk/nvboard.mk 的规则在配置指纹计算前被解析。
# .SECONDEXPANSION 允许这些规则使用转义后的 $$(BUILD_CONFIG_STAMP)，在全部
# mk 文件加载完成、最终 flags 已确定后再解析该依赖。
.SECONDEXPANSION:
