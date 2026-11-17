# External orchestration entry. Ordinary AM Makefiles only build images.
.DEFAULT_GOAL := run
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
override AM_HOME := $(ROOT)/abstract-machine
override YSYX_HOME := $(ROOT)
export AM_HOME YSYX_HOME
APP ?= .
APP := $(abspath $(APP))
ISA ?= riscv32e
PLATFORM ?= core
DUT ?= $(if $(filter core,$(PLATFORM)),npc,ysyxsoc)
REF ?=
ifneq ($(filter-out riscv32e riscv32,$(ISA)),)
$(error ISA must be riscv32e or riscv32)
endif
ifeq ($(filter $(PLATFORM),core soc),)
$(error PLATFORM must be core or soc)
endif
ifneq ($(filter-out nemu npc ysyxsoc,$(DUT) $(REF)),)
$(error models must be nemu, npc or ysyxsoc)
endif
ifeq ($(DUT),)
$(error DUT cannot be empty)
endif
ifneq ($(filter npc,$(DUT) $(REF)),)
ifneq ($(PLATFORM),core)
$(error npc implements PLATFORM=core)
endif
endif
ifneq ($(filter ysyxsoc,$(DUT) $(REF)),)
ifneq ($(PLATFORM),soc)
$(error ysyxsoc implements PLATFORM=soc)
endif
endif

MODEL_HOME_nemu := $(ROOT)/nemu
MODEL_HOME_npc := $(ROOT)/npc/corelib
MODEL_HOME_ysyxsoc := $(ROOT)/npc/soclib
MODEL_SO_nemu := $(MODEL_HOME_nemu)/build/$(ISA)-$(PLATFORM)/nemu.so
MODEL_SO_npc := $(MODEL_HOME_npc)/build/$(ISA)/npc.so
MODEL_SO_ysyxsoc := $(MODEL_HOME_ysyxsoc)/build/$(ISA)/ysyxsoc.so
MODELS := $(sort $(DUT) $(REF))
RUNNER := $(ROOT)/riscv-runner/build/sim-runner
LOG_DIR ?= $(APP)/build/$(ISA)-$(PLATFORM)/log
SDB ?=
INSTTRACE ?=
MTRACE ?=
WAVE ?=
quote = '$(subst ','"'"',$(1))'
RUNNER_ARGS := --dut $(call quote,$(MODEL_SO_$(DUT))) --log-dir $(call quote,$(abspath $(LOG_DIR)))
RUNNER_ARGS += $(if $(REF),--ref $(call quote,$(MODEL_SO_$(REF))))
RUNNER_ARGS += $(if $(SDB),--sdb=$(SDB)) $(if $(INSTTRACE),--insttrace=$(INSTTRACE)) $(if $(MTRACE),--mtrace=$(MTRACE))
RUNNER_ARGS += $(foreach target,$(TRACE_REGS),--trace-reg $(call quote,$(target)))
RUNNER_ARGS += $(foreach target,$(TRACE_MEMS),--trace-mem $(call quote,$(target)))

image:
	$(MAKE) -C $(call quote,$(APP)) ISA=$(ISA) PLATFORM=$(PLATFORM) image
models: $(addprefix model-,$(MODELS))
model-nemu model-npc model-ysyxsoc: model-%:
	@mkdir -p $(ROOT)/build/locks
	@flock $(ROOT)/build/locks/model-$*-$(ISA)-$(PLATFORM).lock \
	  $(MAKE) -C $(MODEL_HOME_$*) ISA=$(ISA) PLATFORM=$(PLATFORM) WAVE=$(WAVE) build
runner:
	@mkdir -p $(ROOT)/build/locks
	@flock $(ROOT)/build/locks/runner.lock $(MAKE) -C $(ROOT)/riscv-runner build

include $(ROOT)/Makefile
run: image models runner
	@image=$$($(MAKE) --no-print-directory -s -C $(call quote,$(APP)) ISA=$(ISA) PLATFORM=$(PLATFORM) print-image) && \
	$(RUNNER) $(RUNNER_ARGS) --image "$$image"; \
	status=$$?; \
	if [ $$status -eq 0 ]; then result=PASS; else result=FAIL; fi; \
	if [ "$(DUT)" = nemu ]; then action='run NEMU'; else action='sim RTL'; fi; \
	flock "$(ROOT)/.git" env MSG="$$action, DUT: $(DUT), Result: $$result" \
	  $(MAKE) -s -C $(ROOT) .git_commit; \
	exit $$status
.PHONY: image models runner run model-nemu model-npc model-ysyxsoc
