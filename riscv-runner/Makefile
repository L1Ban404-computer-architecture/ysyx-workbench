.DEFAULT_GOAL := build
NAME := sim-runner
BEAR ?= bear
BUILD_DIR := $(CURDIR)/build
OBJ_DIR := $(BUILD_DIR)/obj-$(NAME)
BINARY := $(BUILD_DIR)/$(NAME)

# .o 文件保留源码的子目录，两个同名的 .c 文件也能一起编译。
SRCS := $(sort $(shell find "$(CURDIR)/src" -name '*.c'))
OBJS := $(SRCS:$(CURDIR)/src/%.c=$(OBJ_DIR)/%.o)
INCLUDES := -I$(CURDIR)/include -I$(CURDIR)/api/include
CFLAGS ?= -O2 -g

build: $(BINARY)

$(BINARY): $(OBJS) $(CURDIR)/Makefile
	@echo + LD $@
	@$(CC) $(LDFLAGS) -o $@ $(OBJS) -ldl $(LDLIBS)

$(OBJ_DIR)/%.o: $(CURDIR)/src/%.c $(CURDIR)/Makefile
	@echo + CC $<
	@mkdir -p $(@D)
	@$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) -std=gnu11 -Wall -Wextra -MMD -MP -c -o $@ $<

clangd:
	@mkdir -p "$(CURDIR)/build"
	+@$(BEAR) --output "$(CURDIR)/build/compile_commands.json" -- $(MAKE) -B build

clean:
	rm -rf $(BUILD_DIR)

.PHONY: build clangd clean
# 让修改过的头文件触发重新编译。第一次构建时还没有这些 .d 文件。
-include $(OBJS:.o=.d)
