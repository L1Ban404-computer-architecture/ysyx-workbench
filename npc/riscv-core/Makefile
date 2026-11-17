.DEFAULT_GOAL := lint
RVE ?= 1
verilog perf synth lint:
	$(MAKE) -C rtl $@ RVE=$(RVE)
clean:
	rm -rf build
.PHONY: verilog perf synth lint clean
