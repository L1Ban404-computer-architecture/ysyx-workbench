# Model libraries and the standalone HDL checks have separate entry points.
.DEFAULT_GOAL := all
VERILOG_OUT ?= $(CURDIR)/build
include ../Makefile

all: help

help:
	@echo 'Targets: verilog, sim-iverilog IMG=..., sim-iverilog-netlist IMG=... NETLIST=... CELLS=..., clean'
	@echo 'Components: riscv-core (RTL/tools), corelib (npc.so), soclib (ysyxsoc.so)'

verilog:
	$(MAKE) -C riscv-core verilog VERILOG_OUT="$(abspath $(VERILOG_OUT))"

sim-iverilog: verilog
sim-iverilog: IVERILOG_TARGET = run
sim-iverilog-netlist: IVERILOG_TARGET = run-netlist
sim-iverilog sim-iverilog-netlist:
	@$(MAKE) -C riscv-core/iverilog $(IVERILOG_TARGET) \
	  RTL="$(abspath $(VERILOG_OUT))/ysyx_25080230.v" \
	  IMG="$(abspath $(IMG))" NETLIST="$(abspath $(NETLIST))" CELLS="$(abspath $(CELLS))" \
	  WAVE="$(abspath $(WAVE))"; \
	status=$$?; \
	flock "$(YSYX_HOME)/.git" $(MAKE) -s -C "$(YSYX_HOME)" .git_commit \
	  MSG="sim RTL, Icarus: $(IVERILOG_TARGET), Exit: $$status"; \
	exit $$status

clean:
	rm -rf build riscv-core/build corelib/build soclib/build

.PHONY: all help verilog sim-iverilog sim-iverilog-netlist clean
