.DEFAULT_GOAL := lint
RVE ?= 1
verilog perf-new perf-old lint:
	$(MAKE) -C rtl $@ RVE=$(RVE)
clean:
	rm -rf build
.PHONY: verilog perf-new perf-old lint clean
