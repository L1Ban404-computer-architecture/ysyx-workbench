# Build each component explicitly; this directory does not launch simulations.
.DEFAULT_GOAL := all
VERILOG_OUT ?= $(CURDIR)/build

all: help

help:
	@echo 'Targets: verilog, clean'
	@echo 'Components: riscv-core (RTL/tools), corelib (npc.so), soclib (ysyxsoc.so)'

verilog:
	$(MAKE) -C riscv-core verilog VERILOG_OUT="$(abspath $(VERILOG_OUT))"

clean:
	rm -rf build riscv-core/build corelib/build soclib/build

.PHONY: all help verilog clean
