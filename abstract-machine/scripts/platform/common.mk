# Runtime sources and image packaging shared by core and SoC.
PLATFORM_OUT := $(AM_HOME)/build/$(PLATFORM)/platform
include $(AM_HOME)/../platform/consumer.mk

INC_PATH += $(PLATFORM_OUT) $(AM_HOME)/am/src/platform/include
CFLAGS += -ffreestanding -fdata-sections -ffunction-sections
AM_SRCS += platform/trm.c platform/cte.c platform/trap.S platform/vme.c platform/mpe.c \
           platform/ioe/ioe.c platform/ioe/uart.c platform/ioe/timer.c \
           platform/ioe/input.c platform/ioe/gpu.c
LDFLAGS += --gc-sections -e _start

MAINARGS_MAX_LEN = 64
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)
RAW_IMAGE := $(IMAGE).raw.bin
RUN_IMAGE := $(IMAGE).bin
MAINARGS_FILE := $(IMAGE).mainargs

image: $(IMAGE).txt $(RUN_IMAGE)

$(IMAGE).txt: $(IMAGE).elf
	@$(OBJDUMP) -d $< > $@

$(RAW_IMAGE): $(IMAGE).elf
	@echo + OBJCOPY "->" $(IMAGE_REL).raw.bin
	@$(OBJCOPY) -S -O binary $< $@

am_shell_quote = '$(subst ','"'"',$(1))'

$(MAINARGS_FILE): FORCE
	@mkdir -p $(dir $@)
	@printf '%s\n' $(call am_shell_quote,$(mainargs)) > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

# Rebuild from the raw image so mainargs can be changed repeatedly.
$(RUN_IMAGE): $(RAW_IMAGE) $(MAINARGS_FILE) $(AM_HOME)/tools/insert-arg.py
	@cp $(RAW_IMAGE) $@
	@python3 $(AM_HOME)/tools/insert-arg.py $@ $(MAINARGS_MAX_LEN) \
	  $(MAINARGS_PLACEHOLDER) --mainargs-file $(MAINARGS_FILE)

insert-arg: $(RUN_IMAGE)
.PHONY: insert-arg

ifneq ($(filter run,$(GOALS)),)
include $(AM_HOME)/scripts/platform/runner.mk
endif
