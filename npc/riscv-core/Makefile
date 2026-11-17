.DEFAULT_GOAL := lint
RVE ?= 1
verilog perf lint:
	$(MAKE) -C rtl $@ RVE=$(RVE)
clean:
	rm -rf build
.PHONY: verilog perf lint clean
