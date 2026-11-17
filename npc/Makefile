# Model libraries and the standalone HDL checks have separate entry points.
.DEFAULT_GOAL := all
VERILOG_OUT ?= $(CURDIR)/build

all: help

help:
	@echo 'Targets: verilog, sim-iverilog IMG=..., sim-iverilog-netlist IMG=... NETLIST=... CELLS=..., clean'
	@echo 'Components: riscv-core (RTL/tools), corelib (npc.so), soclib (ysyxsoc.so)'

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

.PHONY: all help verilog sim-iverilog sim-iverilog-netlist clean
