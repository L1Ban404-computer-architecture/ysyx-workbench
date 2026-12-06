.DEFAULT_GOAL := build
NAME := sim-runner
BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj-$(NAME)
BINARY := $(BUILD_DIR)/$(NAME)

# .o 文件保留源码的子目录，两个同名的 .c 文件也能一起编译。
SRCS := $(sort $(shell find src -name '*.c'))
OBJS := $(SRCS:src/%.c=$(OBJ_DIR)/%.o)
INC_PATH := include api/include
INCLUDES := $(addprefix -I,$(INC_PATH))
CFLAGS ?= -O2 -g

build: $(BINARY)

$(BINARY): $(OBJS) Makefile
	@echo + LD $@
	@$(CC) $(LDFLAGS) -o $@ $(OBJS) -ldl $(LDLIBS)

$(OBJ_DIR)/%.o: src/%.c Makefile
	@echo + CC $<
	@mkdir -p $(@D)
	@$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) -std=gnu11 -Wall -Wextra -MMD -MP -c -o $@ $<

clean:
	rm -rf $(BUILD_DIR)

.PHONY: build clean
# 让修改过的头文件触发重新编译。第一次构建时还没有这些 .d 文件。
-include $(OBJS:.o=.d)
