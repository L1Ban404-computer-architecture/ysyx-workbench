.DEFAULT_GOAL := build

-include .config
YSYX_HOME ?= $(abspath ..)
ISA ?= $(or $(subst ",,$(CONFIG_ISA)),riscv32e)
PLATFORM ?= $(or $(subst ",,$(CONFIG_PLATFORM)),core)

BEAR ?= bear
BUILD_DIR := $(CURDIR)/build/$(ISA)-$(PLATFORM)
OBJ_DIR   := $(BUILD_DIR)/obj
BINARY    := $(BUILD_DIR)/nemu.so

SRCS := $(sort $(shell find src -type f -name '*.c'))
OBJS := $(SRCS:src/%.c=$(OBJ_DIR)/%.o)

INC_PATH := $(CURDIR)/include $(CURDIR)/src \
            $(YSYX_HOME)/riscv-runner/api/include $(INC_PATH)

PROJECT_CFLAGS := \
    -std=gnu11 -O2 -flto -MMD -MP -Wall -Wextra -Werror \
    $(addprefix -I,$(INC_PATH)) $(PROJECT_CFLAGS) \
    -DISA=NEMU_ISA_ID_$(ISA) -DPLATFORM=NEMU_PLATFORM_ID_$(PLATFORM) \
    $(shell sdl2-config --cflags) -fPIC -fvisibility=hidden
PROJECT_LDFLAGS := -O2 -flto $(PROJECT_LDFLAGS) -shared -fPIC
LIBS += $(shell sdl2-config --libs)

.PHONY: build clangd clean
build: $(BINARY)

$(BINARY): $(OBJS) $(ARCHIVES) Makefile
	@echo "+ LD $@"
	@$(CC) -o "$@" $(OBJS) $(PROJECT_LDFLAGS) $(LDFLAGS) $(ARCHIVES) $(LIBS)
	$(call git_commit,compile NEMU)

$(OBJ_DIR)/%.o: src/%.c Makefile
	@echo "+ CC $<"
	@mkdir -p "$(@D)"
	@$(CC) $(CPPFLAGS) $(PROJECT_CFLAGS) $(CFLAGS) -c -o "$@" "$<"

clangd:
	+@$(BEAR) -- $(MAKE) -B

clean:
	rm -rf build
	rm -f compile_commands.json

-include $(OBJS:.o=.d)

# 工作台的构建记录规则。
-include $(YSYX_HOME)/Makefile
