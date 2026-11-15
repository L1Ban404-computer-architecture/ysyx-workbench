# Shared workspace orchestration. The runner owns contract publication.
override YSYX_HOME := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
PLATFORM ?= ysyxsoc
ifeq ($(filter $(PLATFORM),npc ysyxsoc),)
$(error PLATFORM must be npc or ysyxsoc)
endif
export PLATFORM
RUNNER_HOME := $(YSYX_HOME)/riscv-runner
RISCV_RUNNER_HOME := $(RUNNER_HOME)
CONTRACT_DIR := $(RUNNER_HOME)/api/generated/$(PLATFORM)
CONTRACT_MK := $(CONTRACT_DIR)/rv_contract.mk
CONTRACT_H := $(CONTRACT_DIR)/rv_contract.h
# Invoke the owning producer before Make parses consumers of the generated fields.
ifeq ($(filter clean clean-all clean-contract config menuconfig contract prepare-contract help,$(MAKECMDGOALS)),)
CONTRACT_STATUS := $(shell $(MAKE) --no-print-directory -s -C $(RUNNER_HOME) -f scripts/contract.mk contract PLATFORM=$(PLATFORM) >/dev/null; echo $$?)
ifneq ($(CONTRACT_STATUS),0)
$(error runner could not publish the $(PLATFORM) contract)
endif
include $(CONTRACT_MK)
endif
