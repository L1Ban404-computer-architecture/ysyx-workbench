include ../scripts/platform.mk
YSYX_HOME ?= $(abspath ..)
override NEMU_HOME := $(CURDIR)
RISCV_RUNNER_HOME ?= $(YSYX_HOME)/riscv-runner
RUNNER_API_DIR ?= $(RISCV_RUNNER_HOME)/api/include
RUNNER_CONTRACT_DIR ?= $(CONTRACT_DIR)
RUNNER_CONTRACT_H := $(RUNNER_CONTRACT_DIR)/rv_contract.h
RUNNER_CONTRACT_MK := $(RUNNER_CONTRACT_DIR)/rv_contract.mk

-include $(RUNNER_CONTRACT_MK)

ifneq ($(filter y,$(CONFIG_HAS_DEVICE_VGA) $(CONFIG_HAS_DEVICE_PS2)),)
ifneq ($(MAKECMDGOALS),clean)
SDL2_CONFIG ?= sdl2-config
ifeq ($(shell command -v $(SDL2_CONFIG) 2>/dev/null),)
$(error VGA/PS2 device support requires sdl2-config and the SDL2 development package)
endif
PROJECT_CXXFLAGS += $(shell $(SDL2_CONFIG) --cflags)
LIBS += $(shell $(SDL2_CONFIG) --libs)
endif
endif

include scripts/config.mk
PROJECT_CXXFLAGS += $(HOST_CXXFLAGS)
include src/filelist.mk
SRCS := $(SRCS-y)

# 引入本项目的通用构建规则。
include $(NEMU_HOME)/scripts/build.mk
