.DEFAULT_GOAL := run
CORE := $(abspath ../..)
RVE ?= 1
YOSYS ?= yosys
IVERILOG ?= iverilog
VVP ?= vvp
OUT := $(CORE)/build/iverilog/rve$(RVE)
HDL := $(shell find $(CORE)/rtl -type f \( -name '*.sv' -o -name '*.svh' \) | LC_ALL=C sort)
DUT := $(OUT)/core_test_top.v
TARGET := $(OUT)/sim.vvp
MAX_CYCLES ?= 1000000
$(DUT): core_test_top.sv $(HDL) export.ys $(CORE)/rtl/export_verilog_map.v Makefile
	@mkdir -p $(@D)
	$(YOSYS) -Q -T -q -l $(OUT)/yosys.log \
	  -p 'plugin -i slang' \
	  -p 'read_slang --no-synthesis-define --single-unit --ignore-assertions -DRISCV_CORE_RVE=$(RVE) --top core_test_top $(HDL) core_test_top.sv' \
	  -p 'script export.ys' \
	  -p 'write_verilog -noattr $(DUT)'
$(TARGET): $(DUT) tb.sv Makefile
	$(IVERILOG) -g2012 -s tb -o $@ tb.sv $(DUT)
run: $(TARGET)
	@test -f "$(IMG)" || { echo 'IMG must name a binary'; exit 2; }
	$(if $(WAVE),@mkdir -p "$(dir $(abspath $(WAVE)))")
	$(VVP) $< $(if $(filter %.fst,$(WAVE)),-fst) "+image=$(IMG)" "+max_cycles=$(MAX_CYCLES)" $(if $(WAVE),"+wave=$(abspath $(WAVE))")
.PHONY: run
