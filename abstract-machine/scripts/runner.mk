include $(AM_HOME)/scripts/riscv.mk

ifneq ($(filter run models runner model-nemu model-npc,$(MAKECMDGOALS)),)
# AM 的 run 入口准备裸镜像和选定的模型，由 runner 驱动执行。
YSYX_HOME := $(abspath $(AM_HOME)/..)
export AM_HOME YSYX_HOME

DUT ?=
REF ?=
ifneq ($(DUT),$(firstword $(filter npc nemu,$(DUT))))
$(error DUT must be npc, nemu or empty)
endif
ifneq ($(REF),$(firstword $(filter nemu,$(REF))))
$(error REF must be nemu or empty)
endif

MODEL_HOME_nemu := $(YSYX_HOME)/nemu
MODEL_HOME_npc := $(YSYX_HOME)/npc
MODEL_SO_nemu := $(MODEL_HOME_nemu)/build/$(BUILD_KEY)/nemu.so
MODEL_SO_npc := $(MODEL_HOME_npc)/build/$(BUILD_KEY)/npc.so
MODELS := $(sort $(DUT) $(REF))
RUNNER := $(YSYX_HOME)/riscv-runner/build/sim-runner
LOG_DIR ?= $(DST_DIR)/log
SDB ?=
INSTTRACE ?=
MTRACE ?=
RETIRE_TRACE ?=
RETIRE_TRACE_DEPTH ?=
WAVE ?=

RUNNER_ARGS := --image "$(RUN_IMAGE)" --log-dir "$(abspath $(LOG_DIR))"
RUNNER_ARGS += $(if $(DUT),--dut "$(MODEL_SO_$(DUT))")
RUNNER_ARGS += $(if $(REF),--ref "$(MODEL_SO_$(REF))")
RUNNER_ARGS += $(if $(SDB),--sdb=$(SDB)) $(if $(INSTTRACE),--insttrace=$(INSTTRACE)) $(if $(MTRACE),--mtrace=$(MTRACE))
RUNNER_ARGS += $(if $(RETIRE_TRACE),--retire-trace="$(RETIRE_TRACE)")
RUNNER_ARGS += $(if $(RETIRE_TRACE_DEPTH),--retire-trace-depth="$(RETIRE_TRACE_DEPTH)")
RUNNER_ARGS += $(foreach target,$(TRACE_REGS),--trace-reg "$(target)")
RUNNER_ARGS += $(foreach target,$(TRACE_MEMS),--trace-mem "$(target)")

models: $(addprefix model-,$(MODELS))
model-nemu model-npc: model-%:
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/model-$*-$(BUILD_KEY).lock \
	  $(MAKE) -C $(MODEL_HOME_$*) ISA=$(ISA) PLATFORM=$(PLATFORM) WAVE=$(WAVE) build

runner:
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/runner.lock $(MAKE) -C $(YSYX_HOME)/riscv-runner build

include $(YSYX_HOME)/Makefile
run: image models runner
	$(if $(DUT),$(call git_commit,$(if $(filter nemu,$(DUT)),run NEMU,sim RTL)))
	@$(RUNNER) $(RUNNER_ARGS)

.PHONY: models runner run model-nemu model-npc
endif
