# 集中设置 NPC 路径、ISA 和默认工具。
MAKEFLAGS += --no-print-directory

export NPC_HOME := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
export NPC_CALLER_DIR ?= $(CURDIR)
WORKBENCH := $(abspath $(NPC_HOME)/..)
RUNNER_INCLUDE := $(WORKBENCH)/riscv-runner/api/include

BUILD_ROOT ?= $(NPC_HOME)/build
# 相对路径按最初调用目录解析，供递归 make 共用。
npc_paths = $(abspath $(foreach path,$(1),$(if $(filter /%,$(path)),$(path),$(NPC_CALLER_DIR)/$(path))))
BUILD_DIR := $(call npc_paths,$(BUILD_ROOT))

# ISA 选项统一控制 RTL 的 RV32E 开关和宿主模型的寄存器数。
ISA ?= riscv32e
RVE_riscv32e := 1
RVE_riscv32 := 0
RVE := $(RVE_$(ISA))
ISA_DEFINE := -DRISCV_CORE_RVE=$(RVE)

VERILATOR ?= verilator
PYTHON ?= python3
CXXFLAGS ?= -O2 -g
CFLAGS ?= -O2 -g
