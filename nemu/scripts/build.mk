.DEFAULT_GOAL = build

# 动态模型默认隐藏内部符号，仅由 ABI 入口显式导出。
ifeq ($(SHARE),1)
PROJECT_CXXFLAGS += -fPIC -fvisibility=hidden
PROJECT_LDFLAGS += -shared -fPIC
endif

WORK_DIR  = $(shell pwd)
BUILD_DIR ?= $(WORK_DIR)/build/$(PLATFORM)

INC_PATH := $(WORK_DIR)/src $(INC_PATH)
OBJ_DIR  = $(BUILD_DIR)/obj-nemu
BINARY   = $(BUILD_DIR)/nemu.so

# 编译参数
CXX ?= g++
LD := $(CXX)
INCLUDES = $(addprefix -I, $(INC_PATH))
PROJECT_CXXFLAGS := -std=gnu++20 -O2 -flto -MMD -Wall -Wextra -Werror \
                    -fno-exceptions -fno-rtti $(INCLUDES) $(PROJECT_CXXFLAGS)
PROJECT_LDFLAGS := -O2 -flto $(PROJECT_LDFLAGS)

include $(NEMU_HOME)/scripts/flag-stamp.mk

OBJS = $(SRCS:%.cpp=$(OBJ_DIR)/%.o)

# 对象依赖平台配置和编译选项指纹，切换配置后重新编译。
$(OBJ_DIR)/%.o: %.cpp $(COMPILE_FLAGS_STAMP) $(PLATFORM_DEPS)
	@echo + CXX $<
	@mkdir -p $(dir $@)
	@$(CXX) $(PROJECT_CXXFLAGS) $(CXXFLAGS) -c -o $@ $<

# 自动生成的头文件依赖
-include $(OBJS:.o=.d)

# 构建与清理入口
-include $(YSYX_HOME)/Makefile

build: $(BINARY)

$(BINARY):: $(OBJS) $(ARCHIVES) $(LINK_FLAGS_STAMP)
	@echo + LD $@
	@$(LD) -o $@ $(OBJS) $(PROJECT_LDFLAGS) $(LDFLAGS) $(ARCHIVES) $(LIBS)
	$(call git_commit,compile NEMU)

clean:
	-rm -rf $(BUILD_DIR)

.PHONY: build clean
