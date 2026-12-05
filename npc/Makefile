.DEFAULT_GOAL := all
VERILOG_OUT ?= $(CURDIR)/build

BUILD_KEY := $(ISA)-$(PLATFORM)
BUILD_DIR := $(CURDIR)/build/$(BUILD_KEY)
BACKEND_core := corelib
BACKEND_soc := soclib

all: help

help:
	@echo 'Model: make build ISA=<riscv32e|riscv32> PLATFORM=<core|soc>'
	@echo 'Targets: verilog, sim-iverilog IMG=..., sim-iverilog-netlist IMG=... NETLIST=... CELLS=..., clean'

build:
	$(if $(BACKEND_$(PLATFORM)),,$(error PLATFORM must be core or soc))
	$(MAKE) -C $(BACKEND_$(PLATFORM)) ISA=$(ISA) BUILD_DIR="$(BUILD_DIR)" build

verilog:
	$(MAKE) -C riscv-core verilog VERILOG_OUT="$(abspath $(VERILOG_OUT))"

sim-iverilog: IVERILOG_TARGET = run
sim-iverilog-netlist: IVERILOG_TARGET = run-netlist
sim-iverilog sim-iverilog-netlist:
	$(MAKE) -C riscv-core/iverilog $(IVERILOG_TARGET) \
	  RTL="$(abspath $(VERILOG_OUT))/ysyx_25080230.v" \
	  IMG="$(abspath $(IMG))" NETLIST="$(abspath $(NETLIST))" CELLS="$(abspath $(CELLS))" \
	  WAVE="$(abspath $(WAVE))"

clean:
	rm -rf build riscv-core/build corelib/build soclib/build

.PHONY: all help build verilog sim-iverilog sim-iverilog-netlist clean
