# A consumer sets PLATFORM_OUT before including this file.
PLATFORM_HOME := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
PLATFORM ?= npc
ifeq ($(filter $(PLATFORM),npc ysyxsoc),)
$(error PLATFORM must be npc or ysyxsoc)
endif
ifeq ($(strip $(PLATFORM_OUT)),)
$(error PLATFORM_OUT must point into the consumer build directory)
endif
PLATFORM_CONFIG := $(PLATFORM_HOME)/configs/$(PLATFORM)/.config
PLATFORM_MK := $(PLATFORM_OUT)/platform.mk
PLATFORM_H := $(PLATFORM_OUT)/platform.h
PLATFORM_INPUTS := $(PLATFORM_HOME)/Kconfig $(shell find $(PLATFORM_HOME)/kconfig -type f) \
                   $(PLATFORM_HOME)/scripts/config.py $(PLATFORM_HOME)/consumer.mk
$(PLATFORM_CONFIG):
	@$(MAKE) --no-print-directory -s -C $(PLATFORM_HOME) prepare PLATFORM=$(PLATFORM)
$(PLATFORM_MK) $(PLATFORM_H) &: $(PLATFORM_CONFIG) $(PLATFORM_INPUTS)
	@$(MAKE) --no-print-directory -s -C $(PLATFORM_HOME) generate PLATFORM=$(PLATFORM) OUT_DIR=$(PLATFORM_OUT)
include $(PLATFORM_MK)
PLATFORM_DEPS += $(PLATFORM_H) $(PLATFORM_MK)
