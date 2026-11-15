# Unified platform-contract configuration and publication pipeline.

Q ?= @
RUNNER_HOME := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
KCONFIG_PATH := $(RUNNER_HOME)/tools/kconfig

PLATFORM ?= ysyxsoc
CONFIG_FILE ?= $(RUNNER_HOME)/build/config/$(PLATFORM).config
GENERATED_DIR ?= $(RUNNER_HOME)/api/generated/$(PLATFORM)
DEFAULT_DEFCONFIG ?= $(RUNNER_HOME)/configs/$(PLATFORM)_defconfig

CONF := $(KCONFIG_PATH)/build/conf
MCONF := $(KCONFIG_PATH)/build/mconf
CONTRACT_TOOL := $(RUNNER_HOME)/scripts/contract.py

COMMON_ARGS := \
	--runner-home "$(RUNNER_HOME)" \
	--config-file "$(CONFIG_FILE)" \
	--generated-dir "$(GENERATED_DIR)" \
	--default-defconfig "$(DEFAULT_DEFCONFIG)" \
	--conf "$(CONF)"

$(CONF):
	$(Q)$(MAKE) -s -C $(KCONFIG_PATH) NAME=conf

$(MCONF):
	$(Q)$(MAKE) -s -C $(KCONFIG_PATH) NAME=mconf

prepare-contract: $(CONF)
	$(Q)python3 $(CONTRACT_TOOL) config $(COMMON_ARGS) --defconfig "$(DEFAULT_DEFCONFIG)"

config: $(CONF)
	$(Q)if [ -z "$(strip $(CONFIG))" ]; then \
		echo "config requires CONFIG=<defconfig-file>" >&2; exit 2; \
	fi
	$(Q)python3 $(CONTRACT_TOOL) config $(COMMON_ARGS) \
		--defconfig "$(abspath $(CONFIG))"

menuconfig: $(CONF) $(MCONF)
	$(Q)python3 $(CONTRACT_TOOL) menuconfig $(COMMON_ARGS) --mconf "$(MCONF)"

# Public non-interactive entry for synchronizing the complete configuration
# and all generated contract views.
contract: prepare-contract

clean-contract:
	-$(Q)rm -rf $(GENERATED_DIR) $(CONFIG_FILE) $(CONFIG_FILE).old

.PHONY: prepare-contract config menuconfig contract clean-contract
