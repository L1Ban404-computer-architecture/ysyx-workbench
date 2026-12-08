include $(AM_HOME)/scripts/riscv.mk

ifneq ($(filter run gdb vsdebug models runner model-nemu model-npc,$(MAKECMDGOALS)),)
# AM 的 run 入口准备裸镜像和选定的模型，由 runner 驱动执行。
RUNNER_HOME := $(YSYX_HOME)/riscv-runner

ifneq ($(DUT),$(firstword $(filter npc nemu,$(DUT))))
$(error DUT must be npc, nemu or empty)
endif
ifneq ($(REF),$(firstword $(filter nemu,$(REF))))
$(error REF must be nemu or empty)
endif

MODEL_HOME_nemu := $(NEMU_HOME)
MODEL_HOME_npc := $(NPC_HOME)
MODEL_SO_nemu = $(MODEL_HOME_nemu)/build$(SIM_BUILD_SUBDIR)/$(BUILD_KEY)/nemu.so
MODEL_SO_npc = $(MODEL_HOME_npc)/build$(SIM_BUILD_SUBDIR)/$(BUILD_KEY)/npc.so
RUNNER = $(RUNNER_HOME)/build$(SIM_BUILD_SUBDIR)/sim-runner
SIM_BUILD_ENV = $(if $(SIM_BUILD_SUBDIR),env -u CFLAGS -u CXXFLAGS -u LDFLAGS)
LOG_DIR ?= $(BUILD_DIR)/log

RUNNER_ARGS = --image "$(RUN_IMAGE)" --log-dir "$(LOG_DIR)"
RUNNER_ARGS += $(if $(DUT),--dut "$(MODEL_SO_$(DUT))")
RUNNER_ARGS += $(if $(REF),--ref "$(MODEL_SO_$(REF))")
RUNNER_ARGS += $(if $(SDB),--sdb=$(SDB)) $(if $(INSTTRACE),--insttrace=$(INSTTRACE)) $(if $(MTRACE),--mtrace=$(MTRACE))
RUNNER_ARGS += $(if $(RETIRE_TRACE),--retire-trace="$(RETIRE_TRACE)")
RUNNER_ARGS += $(if $(RETIRE_TRACE_DEPTH),--retire-trace-depth="$(RETIRE_TRACE_DEPTH)")
RUNNER_ARGS += $(foreach target,$(TRACE_REGS),--trace-reg "$(target)")
RUNNER_ARGS += $(foreach target,$(TRACE_MEMS),--trace-mem "$(target)")

MODEL_BUILD_ARGS ?=
models: $(addprefix model-,$(sort $(DUT) $(REF)))

model-nemu model-npc: model-%:
	@$(SIM_BUILD_ENV) $(MAKE) -C $(MODEL_HOME_$*) \
	  ISA=$(ISA) PLATFORM=$(PLATFORM) WAVE=$(WAVE) $(MODEL_BUILD_ARGS) build

RUNNER_BUILD_ARGS ?=
runner:
	@$(SIM_BUILD_ENV) $(MAKE) -C $(RUNNER_HOME) $(RUNNER_BUILD_ARGS) build

include $(YSYX_HOME)/Makefile

GDB ?= gdb
ifneq ($(filter gdb vsdebug,$(MAKECMDGOALS)),)
SIM_BUILD_SUBDIR := /debug
GDB_FLAGS := -O0 -g -fno-lto
runner: override RUNNER_BUILD_ARGS += BUILD_DIR='$(patsubst %/,%,$(dir $(RUNNER)))' CFLAGS+='$(GDB_FLAGS)'
model-nemu: override MODEL_BUILD_ARGS += BUILD_DIR='$(patsubst %/,%,$(dir $(MODEL_SO_nemu)))' CFLAGS+='$(GDB_FLAGS)' LDFLAGS+=-fno-lto
model-npc: override MODEL_BUILD_ARGS += BUILD_DIR='$(patsubst %/,%,$(dir $(MODEL_SO_npc)))' CFLAGS+='$(GDB_FLAGS)' CXXFLAGS+='$(GDB_FLAGS)'
endif

run gdb: image models runner
	$(if $(and $(filter run,$@),$(DUT)),$(call git_commit,$(if $(filter nemu,$(DUT)),run NEMU,sim RTL)))
	@$(if $(filter gdb,$@),$(GDB) --args )"$(RUNNER)" $(RUNNER_ARGS)

# VSCode control 在交互式 shell 中定义 vsdebug，并从工作区根目录解析程序路径。
vsdebug: image models runner
	@timeout 5s "$${SHELL:-/bin/zsh}" -ic 'vsdebug "$$@"' vsdebug \
	  "$(patsubst $(YSYX_HOME)/%,%,$(RUNNER))" $(RUNNER_ARGS) || { \
	    status=$$?; \
	    if [ "$$status" -eq 124 ]; then \
	      printf '%s\n' 'vsdebug timed out. Open the ysyx-workbench folder in VS Code with VSCode control enabled.' >&2; \
	    fi; \
	    exit "$$status"; \
	  }

.PHONY: models runner run gdb vsdebug model-nemu model-npc
endif
