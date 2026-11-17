.DEFAULT_GOAL := check
RVE ?= 1
check verilog perf synth lint:
	$(MAKE) -C rtl $@ RVE=$(RVE)
check-export:
	@mkdir -p build/export
	@yosys -Q -T -s tests/export/reset_enable.ys > build/export/reset-enable.log
formal-icache:
	$(MAKE) -C tests/formal/icache
sim-iverilog:
	$(MAKE) -C tests/iverilog run IMG="$(abspath $(IMG))" RVE=$(RVE)
clean:
	rm -rf build
.PHONY: check verilog perf synth lint check-export formal-icache sim-iverilog clean
