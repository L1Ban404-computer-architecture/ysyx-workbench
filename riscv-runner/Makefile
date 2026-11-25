.DEFAULT_GOAL := build
CXX ?= g++
BUILD_DIR := build
TARGET := $(BUILD_DIR)/sim-runner
# 收集程序入口和各模块源码，保留相对路径以区分同名对象文件。
SRCS := $(sort $(wildcard src/*.cpp src/*/*.cpp))
OBJS := $(SRCS:src/%.cpp=$(BUILD_DIR)/obj/%.o)
CXXFLAGS ?= -O2 -g
CPPFLAGS += -Iinclude -Iapi/include
CXXFLAGS += -std=c++17 -Wall -Wextra -MMD -MP
build: $(TARGET)
$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS) -ldl $(LDLIBS)
# 并行编译时按需创建对象目录，编译器同时生成头文件依赖。
$(BUILD_DIR)/obj/%.o: src/%.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<
clean:
	rm -rf $(BUILD_DIR)
.PHONY: build clean
# 首次构建时依赖文件尚未生成，允许缺失。
-include $(OBJS:.o=.d)
