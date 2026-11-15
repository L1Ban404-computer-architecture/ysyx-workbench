.DEFAULT_GOAL := build
PLATFORM ?= ysyxsoc
YSYX_HOME := $(abspath ..)
MODEL := $(if $(filter npc,$(PLATFORM)),standalone,soc)

build lint:
	$(MAKE) -C sim/$(MODEL) $@ PLATFORM=$(PLATFORM)

verilog:
	$(MAKE) -C rtl verilog RVE=1 VERILOG_OUT=$(YSYX_HOME)/npc/build

check:
	$(MAKE) -C rtl check RVE=1

formal-icache:
	$(MAKE) -C tests/formal/icache formal-icache

sim-iverilog: verilog
	$(MAKE) -C sim/iverilog run IMG="$(abspath $(IMG))"

sim-iverilog-netlist:
	$(MAKE) -C sim/iverilog run-gate IMG="$(abspath $(IMG))" NETLIST="$(abspath $(NETLIST))" CELLS="$(abspath $(CELLS))"

run:
	$(MAKE) -C ../riscv-runner run PLATFORM=$(PLATFORM) IMAGE="$(abspath $(IMG))"

clean:
	rm -rf build

.PHONY: build lint verilog check formal-icache sim-iverilog sim-iverilog-netlist run clean
