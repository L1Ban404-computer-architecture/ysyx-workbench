# SPDX-License-Identifier: Apache-2.0
.DEFAULT_GOAL := generate

ROOT := $(abspath .)
WORKSPACE ?= $(abspath ..)
BUILD_DIR ?= $(ROOT)/build
RUNNER_HOME ?= $(WORKSPACE)/riscv-runner
MINI_SOC_HOME ?= $(WORKSPACE)/mini-soc
YSYX_SOC_HOME ?= $(WORKSPACE)/ysyx-soc
AM_HOME ?= $(WORKSPACE)/abstract-machine
MILL ?= mill
PYTHON ?= python3
YOSYS ?= yosys
VERILATOR ?= verilator
SBY ?= sby
ifneq ($(origin COURSIER_CACHE),undefined)
export COURSIER_CACHE
endif

# The runner owns the platform contract. Read its ISA choice without resetting it.
-include $(RUNNER_HOME)/.config
RVE ?= $(if $(filter y,$(CONFIG_RVE)),1,0)
ifeq ($(filter $(RVE),0 1),)
$(error RVE must be 0 or 1)
endif
DUT ?= npc
ifeq ($(filter $(DUT),npc soc),)
$(error DUT must be npc or soc)
endif
REF ?= nemu
TOP ?= ysyx_25080230
WAVE ?=
ALL ?=
TIMEOUT ?= 180

GEN_DIR := $(abspath $(BUILD_DIR)/generated/rve$(RVE))
RTL_DIR := $(GEN_DIR)/rtl
FILELIST := $(GEN_DIR)/rtl.f
MODEL_DIR := $(abspath $(BUILD_DIR)/models/rve$(RVE)/$(DUT))
MODEL_HOME_npc := $(MINI_SOC_HOME)
MODEL_HOME_soc := $(YSYX_SOC_HOME)
MODEL_SO := $(MODEL_DIR)/$(DUT).so
LOG_DIR ?= $(abspath $(BUILD_DIR)/log/rve$(RVE)/$(DUT))
GEN_INPUTS := Makefile $(wildcard build.mill .mill-version) $(shell find src scripts rtl -type f \
	\( -name '*.scala' -o -name '*.sv' -o -name '*.py' \) 2>/dev/null)

export YSYX_HOME := $(WORKSPACE)
export AM_HOME

.PHONY: generate contract model lint lint-npc lint-soc check test-units test-core test-abi test-components smoke cpu-tests \
	rt-thread rt-thread-check formal-icache doctor help clean

generate: $(FILELIST)

$(FILELIST): $(GEN_INPUTS)
	@mkdir -p $(GEN_DIR)
	$(MILL) --no-server core.run $(GEN_DIR) $(RVE)
	$(PYTHON) scripts/integration.py filelist $(RTL_DIR) $@
	@touch $@

contract:
	$(MAKE) -C $(RUNNER_HOME) contract
	$(PYTHON) scripts/integration.py contract $(RUNNER_HOME)/api/generated/rv_contract.mk $(RVE)

# Command-line overrides select the new RTL and keep the existing model caches intact.
model: contract generate
	$(MAKE) -C $(MODEL_HOME_$(DUT)) build \
		RUNNER_HOME=$(RUNNER_HOME) RISCV_CORE_HOME=$(GEN_DIR) \
		BUILD_DIR=$(MODEL_DIR) CORE_FILELIST=$(FILELIST) WAVE=$(WAVE)

lint: contract generate
	$(MAKE) -C $(MODEL_HOME_$(DUT)) lint \
		RUNNER_HOME=$(RUNNER_HOME) RISCV_CORE_HOME=$(GEN_DIR) \
		BUILD_DIR=$(MODEL_DIR) CORE_FILELIST=$(FILELIST)

lint-npc:
	$(MAKE) lint DUT=npc

lint-soc:
	$(MAKE) lint DUT=soc

# Use the same slang/Yosys frontend as riscv-core, over this implementation's RTL.
check: generate
	$(YOSYS) -p 'plugin -i slang; read_slang -D SYNTHESIS --single-unit --top $(TOP) -f $(FILELIST)'

test-units:
	$(PYTHON) tests/units.py --rve $(RVE) --mill $(MILL) --build $(BUILD_DIR)/units/rve$(RVE)

test-core:
	$(PYTHON) tests/core.py --rve $(RVE) --mill $(MILL) --build $(BUILD_DIR)/core-tests/rve$(RVE)

test-abi: generate
	$(PYTHON) tests/abi.py --rve $(RVE) --generated $(RTL_DIR) --build $(BUILD_DIR)/abi/rve$(RVE)

test-cache:
	$(PYTHON) tests/cache.py $(BUILD_DIR)/cache-tests --mill $(MILL) --verilator $(VERILATOR)

test-components: generate
	$(PYTHON) tests/components.py $(RTL_DIR)/RiscvSystem.sv \
		$(BUILD_DIR)/tests/components/rve$(RVE) --verilator $(VERILATOR)

CPU_TESTS := $(WORKSPACE)/am-kernels/tests/cpu-tests
RT_THREAD := $(WORKSPACE)/am-kernels/rt-thread-am/bsp/abstract-machine
RUN_OPTIONS = ARCH=runner DUT=$(DUT) REF=$(REF) RUNNER_DUT=$(MODEL_SO) \
	RISCV_RUNNER_HOME=$(RUNNER_HOME) LOG_DIR=$(LOG_DIR)/runner WAVE=

# cpu-tests deliberately collects child failures. Check its PASS/FAIL summary too.
smoke: model
	+$(PYTHON) scripts/integration.py cpu-tests --log $(LOG_DIR)/smoke.log -- \
		$(MAKE) -C $(CPU_TESTS) $(RUN_OPTIONS) ALL=dummy run

cpu-tests: model
	+$(PYTHON) scripts/integration.py cpu-tests --log $(LOG_DIR)/cpu-tests.log -- \
		$(MAKE) -C $(CPU_TESTS) $(RUN_OPTIONS) $(if $(strip $(ALL)),ALL="$(ALL)") run

# Interactive run: interrupt only sim-runner after checking the guest output.
rt-thread: model
	$(MAKE) -C $(RT_THREAD) $(RUN_OPTIONS) run

# The current BSP runs help at boot. Wait for the returned shell prompt, then
# SIGINT this runner only and allow all outer Make processes to finish tracing.
rt-thread-check: model
	+$(PYTHON) scripts/integration.py rt-thread --log $(LOG_DIR)/rt-thread.log \
		--timeout $(TIMEOUT) --uart-source $(RT_THREAD)/src/uart.c -- \
		$(MAKE) -C $(RT_THREAD) $(RUN_OPTIONS) run

# Reuse the original bounded cache consistency workload with the generated RTL.
formal-icache: generate
	$(PYTHON) scripts/integration.py formal $(RTL_DIR) \
		$(WORKSPACE)/riscv-core/formal/icache $(BUILD_DIR)/formal/rve$(RVE)/icache.sby
	cd $(ROOT) && $(SBY) -f --prefix $(abspath $(BUILD_DIR)/formal/rve$(RVE)/icache) \
		$(abspath $(BUILD_DIR)/formal/rve$(RVE)/icache.sby)

doctor:
	@for tool in $(MILL) java $(VERILATOR) $(YOSYS) $(SBY) riscv64-unknown-elf-gcc; do \
		command -v "$$tool" || exit 1; done
	@echo 'COURSIER_CACHE=$(COURSIER_CACHE) (empty uses the tool default)'
	@echo 'Runner configuration: $(RUNNER_HOME)/.config; RVE=$(RVE)'

help:
	@echo 'generate          Elaborate Chisel RTL; RVE defaults to the runner configuration'
	@echo 'check             Check synthesis semantics; TOP=ysyx_25080230 or riscv_core_sim'
	@echo 'test-units        Compare the decoder and CSR behavior with the original RTL'
	@echo 'test-core         Exercise forwarding, fences and precise traps with bus delays'
	@echo 'test-abi          Lint the direct CoreBus top and compare published ABI layouts'
	@echo 'test-components   Randomly verify the AXI adapter and branch predictor'
	@echo 'test-cache        Verify cache data, errors and replacement across four geometries'
	@echo 'lint[-npc|-soc]   Lint the existing wrapper using the generated CPU'
	@echo 'model             Build an isolated runner DUT; DUT=npc (default) or soc'
	@echo 'smoke             Run cpu-tests dummy against NEMU and check the test summary'
	@echo 'cpu-tests         Run all CPU tests, or select ALL="add load-store ..."'
	@echo 'rt-thread         Run the RT-Thread workload interactively'
	@echo 'rt-thread-check   Verify the boot help output and prompt, then stop this runner'
	@echo 'formal-icache     Run the existing bounded cache consistency workload'
	@echo 'doctor            Locate tools and show the active ISA and optional cache override'
	@echo 'clean             Remove local build/ and Mill out/'

clean:
	rm -rf $(BUILD_DIR) out
