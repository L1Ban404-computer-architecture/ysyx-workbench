.DEFAULT_GOAL := build
NEMU_HOME := $(CURDIR)
YSYX_HOME := $(abspath ..)
ISA ?= riscv32e
PLATFORM ?= core
ifeq ($(filter $(ISA),riscv32e riscv32),)
$(error ISA must be riscv32e or riscv32)
endif
RVE := $(if $(filter riscv32e,$(ISA)),1,0)
BUILD_DIR := $(CURDIR)/build/$(ISA)-$(PLATFORM)
PLATFORM_OUT := $(BUILD_DIR)/platform
ifneq ($(MAKECMDGOALS),clean)
include ../platform/consumer.mk
endif
RUNNER_API_DIR := $(abspath ../riscv-runner/api/include)
PROJECT_CXXFLAGS += -DCONFIG_XLEN=32 -DCONFIG_RVE=$(RVE) -DCONFIG_GPR_COUNT=$(if $(filter 1,$(RVE)),16,32)
ifneq ($(filter y,$(CONFIG_HAS_DEVICE_VGA) $(CONFIG_HAS_DEVICE_PS2)),)
PROJECT_CXXFLAGS += $(shell sdl2-config --cflags)
LIBS += $(shell sdl2-config --libs)
endif
include src/filelist.mk
SRCS := $(SRCS-y)
include scripts/build.mk
