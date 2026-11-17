# Native AM run target: image, selected model libraries, then the engine.
YSYX_HOME := $(abspath $(AM_HOME)/..)
export AM_HOME YSYX_HOME

DUT ?= $(if $(filter core,$(PLATFORM)),npc,ysyxsoc)
REF ?=
ifneq ($(words $(DUT)),1)
$(error DUT must select one model)
endif
ifeq ($(filter $(DUT),nemu npc ysyxsoc),)
$(error DUT must be nemu, npc or ysyxsoc)
endif
ifneq ($(strip $(REF)),)
ifneq ($(REF),nemu)
$(error REF must be nemu or empty)
endif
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

MODEL_HOME_nemu := $(YSYX_HOME)/nemu
MODEL_HOME_npc := $(YSYX_HOME)/npc/corelib
MODEL_HOME_ysyxsoc := $(YSYX_HOME)/npc/soclib
MODEL_SO_nemu := $(MODEL_HOME_nemu)/build/$(ISA)-$(PLATFORM)/nemu.so
MODEL_SO_npc := $(MODEL_HOME_npc)/build/$(ISA)/npc.so
MODEL_SO_ysyxsoc := $(MODEL_HOME_ysyxsoc)/build/$(ISA)/ysyxsoc.so
MODELS := $(sort $(DUT) $(REF))
RUNNER := $(YSYX_HOME)/riscv-runner/build/sim-runner
LOG_DIR ?= $(DST_DIR)/log
SDB ?=
INSTTRACE ?=
MTRACE ?=
WAVE ?=

RUNNER_ARGS := --dut $(call am_shell_quote,$(MODEL_SO_$(DUT))) \
               --image $(call am_shell_quote,$(RUN_IMAGE)) \
               --log-dir $(call am_shell_quote,$(abspath $(LOG_DIR)))
RUNNER_ARGS += $(if $(REF),--ref $(call am_shell_quote,$(MODEL_SO_$(REF))))
RUNNER_ARGS += $(if $(SDB),--sdb=$(SDB)) $(if $(INSTTRACE),--insttrace=$(INSTTRACE)) $(if $(MTRACE),--mtrace=$(MTRACE))
RUNNER_ARGS += $(foreach target,$(TRACE_REGS),--trace-reg $(call am_shell_quote,$(target)))
RUNNER_ARGS += $(foreach target,$(TRACE_MEMS),--trace-mem $(call am_shell_quote,$(target)))

models: $(addprefix model-,$(MODELS))
model-nemu model-npc model-ysyxsoc: model-%:
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/model-$*-$(ISA)-$(PLATFORM).lock \
	  $(MAKE) -C $(MODEL_HOME_$*) ISA=$(ISA) PLATFORM=$(PLATFORM) WAVE=$(WAVE) build

runner:
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/runner.lock $(MAKE) -C $(YSYX_HOME)/riscv-runner build

include $(YSYX_HOME)/Makefile
run: image models runner
	@$(RUNNER) $(RUNNER_ARGS); \
	status=$$?; \
	if [ $$status -eq 0 ]; then result=PASS; else result=FAIL; fi; \
	if [ "$(DUT)" = nemu ]; then action='run NEMU'; else action='sim RTL'; fi; \
	flock "$(YSYX_HOME)/.git" env MSG="$$action, DUT: $(DUT), Result: $$result" \
	  $(MAKE) -s -C $(YSYX_HOME) .git_commit; \
	exit $$status

.PHONY: models runner run model-nemu model-npc model-ysyxsoc
