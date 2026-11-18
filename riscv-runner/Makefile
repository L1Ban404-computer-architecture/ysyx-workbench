.DEFAULT_GOAL := build
CXX ?= g++
BUILD_DIR := build
TARGET := $(BUILD_DIR)/sim-runner
SRCS := $(sort $(wildcard src/*.cpp))
OBJS := $(SRCS:src/%.cpp=$(BUILD_DIR)/obj/%.o)
CXXFLAGS ?= -O2 -g
CPPFLAGS += -Iinclude -Iapi/include
CXXFLAGS += -std=c++17 -Wall -Wextra -MMD -MP
build: $(TARGET)
$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS) -ldl $(LDLIBS)
$(BUILD_DIR)/obj/%.o: src/%.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<
clean:
	rm -rf $(BUILD_DIR)
.PHONY: build clean
-include $(OBJS:.o=.d)
