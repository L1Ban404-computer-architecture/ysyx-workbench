# AM consumes target layout; it never builds a simulator.
PLATFORM_OUT := $(AM_HOME)/build/$(PLATFORM)/platform
include $(AM_HOME)/../platform/consumer.mk
INC_PATH += $(PLATFORM_OUT) $(AM_HOME)/am/src/platform/include
CFLAGS += -ffreestanding -fdata-sections -ffunction-sections
AM_SRCS += platform/trm.c platform/cte.c platform/trap.S platform/vme.c platform/mpe.c \
           platform/ioe/ioe.c platform/ioe/uart.c platform/ioe/timer.c \
           platform/ioe/input.c platform/ioe/gpu.c
ifeq ($(CONFIG_PLATFORM_CORE),y)
AM_SRCS += platform/start-core.S
LDSCRIPTS += $(AM_HOME)/scripts/platform/core-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/core.ld
LDFLAGS += --defsym=__am_ram_base=$(CONFIG_MEMORY_RAM_BASE) --defsym=__am_ram_size=$(CONFIG_MEMORY_RAM_SIZE) \
           --defsym=__am_image_load_base=$(CONFIG_IMAGE_LOAD_BASE) \
           --defsym=__am_reset_vector=$(CONFIG_RESET_VECTOR) \
           --defsym=__am_image_max_size=$(CONFIG_IMAGE_MAX_SIZE)
else
AM_SRCS += platform/start.S platform/bootloader.c
LDSCRIPTS += $(AM_HOME)/scripts/platform/soc-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/soc.ld
LDFLAGS += --defsym=__am_image_load_base=$(CONFIG_IMAGE_LOAD_BASE) \
           --defsym=__am_image_max_size=$(CONFIG_IMAGE_MAX_SIZE) \
           --defsym=__am_reset_vector=$(CONFIG_RESET_VECTOR) \
           --defsym=__am_sram_base=$(CONFIG_MEMORY_SRAM_BASE) \
           --defsym=__am_sram_size=$(CONFIG_MEMORY_SRAM_SIZE) \
           --defsym=__am_sdram_base=$(CONFIG_MEMORY_SDRAM_BASE) \
           --defsym=__am_sdram_size=$(CONFIG_MEMORY_SDRAM_SIZE)
endif
LDFLAGS += --gc-sections -e _start
MAINARGS_MAX_LEN := 64
MAINARGS_PLACEHOLDER := __AM_MAINARGS_PLACEHOLDER__
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)
RAW_IMAGE := $(IMAGE).raw.bin
RUN_IMAGE := $(IMAGE).bin
MAINARGS_FILE := $(IMAGE).mainargs

# 公共 Makefile 负责生成 ELF；runner 平台把 ELF 转换为反汇编文本和
# 可加载的裸二进制。这里使用真实文件目标，避免重复 make image 时无谓 objcopy。
image: $(IMAGE).txt $(RUN_IMAGE)

$(IMAGE).txt: $(IMAGE).elf
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt

$(RAW_IMAGE): $(IMAGE).elf
	@echo + OBJCOPY "->" $(IMAGE_REL).raw.bin
	@$(OBJCOPY) -S -O binary $(IMAGE).elf $(RAW_IMAGE)

# mainargs 是命令行变量，不是普通文件；用内容稳定的记录文件把它纳入
# 依赖图。参数未变化时不刷新 mtime，下游镜像也就不会重新注入。
am_shell_quote = '$(subst ','"'"',$(1))'

$(MAINARGS_FILE): FORCE
	@mkdir -p $(dir $@)
	@printf '%s\n' $(call am_shell_quote,$(mainargs)) > $@.tmp
	@tmp="$@.tmp"; \
	if [ ! -f "$@" ] || ! cmp -s "$$tmp" "$@"; then \
	  mv "$$tmp" "$@"; \
	else \
	  rm -f "$$tmp"; \
	fi

# RUN_IMAGE 是传给 runner 的最终镜像。它总是从未注入参数的 RAW_IMAGE
# 重新生成，避免 insert-arg.py 对同一个 .bin 反复替换占位符。
$(RUN_IMAGE): $(RAW_IMAGE) $(MAINARGS_FILE) $(AM_HOME)/tools/insert-arg.py
	@cp $(RAW_IMAGE) $(RUN_IMAGE)
	@python3 $(AM_HOME)/tools/insert-arg.py $(RUN_IMAGE) $(MAINARGS_MAX_LEN) \
	  $(MAINARGS_PLACEHOLDER) --mainargs-file $(MAINARGS_FILE)

insert-arg: $(RUN_IMAGE)


.PHONY: insert-arg
