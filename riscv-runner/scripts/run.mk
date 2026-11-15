# Model selection and sim-runner arguments for `make run`.
override NEMU_HOME := $(YSYX_HOME)/nemu
override NPC_HOME := $(YSYX_HOME)/npc/sim/standalone
override YSYX_SOC_HOME := $(YSYX_HOME)/npc/sim/soc

DUT ?= $(if $(filter npc,$(PLATFORM)),npc,soc)
REF ?=
LOG_DIR ?= build/$(PLATFORM)/log
WAVE ?=
SURFER ?= surfer
SDB ?=
TRACE_REG ?=
TRACE_REGS ?=
TRACE_MEM ?=
TRACE_MEMS ?=
MTRACE ?=
INSTTRACE ?=

RUNNER_MODEL_HOME_nemu := $(NEMU_HOME)
RUNNER_MODEL_HOME_npc := $(NPC_HOME)
RUNNER_MODEL_HOME_soc := $(YSYX_SOC_HOME)
RUNNER_SO_nemu := $(NEMU_HOME)/build/$(PLATFORM)/nemu.so
RUNNER_SO_npc := $(YSYX_HOME)/npc/build/$(PLATFORM)/standalone/npc.so
RUNNER_SO_soc := $(YSYX_HOME)/npc/build/$(PLATFORM)/soc/soc.so

# Explicit shared-object paths skip automatic model builds.
RUNNER_DUT_CUSTOM := $(if $(filter undefined,$(origin RUNNER_DUT)),,1)
RUNNER_REF_CUSTOM := $(if $(filter undefined,$(origin RUNNER_REF)),,1)
RUNNER_DUT ?= $(RUNNER_SO_$(DUT))
RUNNER_REF ?= $(RUNNER_SO_$(REF))
RUNNER_BUILTINS := $(sort \
  $(if $(RUNNER_DUT_CUSTOM),,$(if $(RUNNER_MODEL_HOME_$(DUT)),$(DUT))) \
  $(if $(RUNNER_REF_CUSTOM),,$(filter nemu,$(REF))))
RUNNER_MODEL_TARGETS := $(addprefix build-model-,$(RUNNER_BUILTINS))
RUNNER_DUT_LABEL := $(if $(RUNNER_DUT_CUSTOM),$(RUNNER_DUT),$(DUT))

WAVE_FILE ?= $(LOG_DIR)/dut-$(DUT)-wave.fst
WAVE_SCRIPT_npc := $(NPC_HOME)/waveforms/mini-soc.sucl
WAVE_SCRIPT_soc := $(YSYX_SOC_HOME)/waveforms/ysyx-soc.sucl
WAVE_SCRIPT ?= $(WAVE_SCRIPT_$(DUT))

# Preserve spaces and apostrophes in paths passed through shell recipes.
runner_shell_quote = '$(subst ','"'"',$(1))'
RUNNER_ARGS := --dut $(call runner_shell_quote,$(RUNNER_DUT))
RUNNER_ARGS += --image $(call runner_shell_quote,$(IMAGE))
RUNNER_ARGS += --log-dir $(call runner_shell_quote,$(LOG_DIR))
RUNNER_ARGS += $(if $(or $(strip $(REF)),$(strip $(RUNNER_REF))),--ref $(call runner_shell_quote,$(RUNNER_REF)))
RUNNER_ARGS += $(if $(strip $(SDB)),--sdb=$(call runner_shell_quote,$(SDB)))
RUNNER_ARGS += $(foreach target,$(strip $(TRACE_REGS) $(TRACE_REG)),--trace-reg $(call runner_shell_quote,$(target)))
RUNNER_ARGS += $(foreach target,$(strip $(TRACE_MEMS) $(TRACE_MEM)),--trace-mem $(call runner_shell_quote,$(target)))
RUNNER_ARGS += $(if $(strip $(MTRACE)),--mtrace=$(call runner_shell_quote,$(MTRACE)))
RUNNER_ARGS += $(if $(strip $(INSTTRACE)),--insttrace=$(call runner_shell_quote,$(INSTTRACE)))

# WAVE controls how a built-in RTL model is compiled, so Make must check it.
ifneq ($(filter run,$(MAKECMDGOALS)),)
ifneq ($(strip $(WAVE)),)
ifeq ($(filter $(DUT),npc soc),)
$(error WAVE requires DUT=npc or DUT=soc)
endif
ifneq ($(RUNNER_DUT_CUSTOM),)
$(error WAVE requires a built-in DUT)
endif
endif
endif

build-model-nemu build-model-npc build-model-soc: build-model-%: | prepare-contract
	@mkdir -p $(YSYX_HOME)/build/locks
	@flock $(YSYX_HOME)/build/locks/model-$*-$(PLATFORM).lock $(MAKE) -C $(call runner_shell_quote,$(RUNNER_MODEL_HOME_$*)) build

.PHONY: build-model-nemu build-model-npc build-model-soc
