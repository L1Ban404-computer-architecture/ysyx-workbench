# riscv-runner top-level make. Source files are collected directly from src/.
# Platform-contract generation remains delegated to scripts/contract.mk.

.DEFAULT_GOAL := build

include ../scripts/platform.mk
CXX ?= g++
BUILD_DIR ?= build/$(PLATFORM)
OBJ_DIR := $(BUILD_DIR)/obj/sim-runner
TARGET := $(BUILD_DIR)/sim-runner
SRCS := $(sort $(wildcard src/*.cpp))
OBJS := $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

INC_PATH := include api/include $(CONTRACT_DIR)
CXXFLAGS ?= -O2 -g
RUNNER_CPPFLAGS := $(addprefix -I,$(INC_PATH))
RUNNER_CXXFLAGS := -std=c++17 -Wall -Wextra -MMD -MP
RUNNER_LDLIBS := -ldl

-include $(YSYX_HOME)/Makefile
include scripts/run.mk
include scripts/help.mk

# Separate Make invocations share this binary when CI runs applications in parallel.
build:
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/runner-$(PLATFORM).lock $(MAKE) --no-print-directory _build

_build: $(TARGET)

run: build $(RUNNER_MODEL_TARGETS)
	@set +e; \
	$(TARGET) $(RUNNER_ARGS); \
	status=$$?; \
	if [ $$status -eq 0 ]; then result=PASS; else result=FAIL; fi; \
	dut_label=$(call runner_shell_quote,$(RUNNER_DUT_LABEL)); \
	if [ "$$dut_label" = nemu ]; then action="run NEMU"; else action="sim RTL"; fi; \
	message="$$action, DUT: $$dut_label, Result: $$result"; \
	flock "$(LOCK_DIR)" env MSG="$$message" $(MAKE) -C "$(YSYX_HOME)" .git_commit; \
	sync "$(LOCK_DIR)"; \
	exit $$status

wave: $(WAVE_FILE) $(WAVE_SCRIPT)
	$(SURFER) $(call runner_shell_quote,$(WAVE_FILE)) --command-file $(call runner_shell_quote,$(WAVE_SCRIPT))

$(TARGET): $(OBJS)
	@echo + LD $@
	@mkdir -p $(dir $@)
	@$(CXX) -o $@ $(OBJS) $(LDFLAGS) $(RUNNER_LDLIBS) $(LDLIBS)

$(OBJ_DIR)/%.o: %.cpp
	@echo + CXX $<
	@mkdir -p $(dir $@)
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(RUNNER_CPPFLAGS) $(RUNNER_CXXFLAGS) -c -o $@ $<

prepare-contract contract clean-contract:
	@$(MAKE) -f scripts/contract.mk $@

clean:
	-rm -rf $(BUILD_DIR)

-include $(DEPS)

.PHONY: build _build run wave help prepare-contract contract clean-contract clean
