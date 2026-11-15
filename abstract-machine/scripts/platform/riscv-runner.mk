# riscv-runner 平台规则：只描述 AM 在 runner 上运行所需的平台源码、
# 链接脚本、打包方式和 run 入口。contract 读取和 ISA 选择由 scripts/runner.mk
# 统一负责。


DUT ?= $(if $(filter npc,$(PLATFORM)),npc,soc)
REF ?=
LOG_DIR ?= $(abspath build/log)
RUNNER_LOG_DIR := $(abspath $(LOG_DIR))
WAVE ?=
WAVE_FILE ?= $(RUNNER_LOG_DIR)/dut-$(DUT)-wave.fst
WAVE_SCRIPT ?=
SURFER ?= surfer

# 平台基础源码。使用 += 是为了保留 ISA 层先追加的 helper 源码。
AM_SRCS +=            riscv-runner/trm.c \
           riscv-runner/ioe/ioe.c \
           riscv-runner/ioe/timer.c \
           riscv-runner/ioe/uart.c \
           riscv-runner/ioe/input.c \
           riscv-runner/ioe/gpu.c \
           riscv-runner/cte.c \
           riscv-runner/trap.S \
           riscv-runner/vme.c \
           riscv-runner/mpe.c

# runner 是裸机目标：使用独立入口、链接脚本和 gc-sections，且包含 runner
# 生成的 contract 头文件。
CFLAGS    += -ffreestanding -fdata-sections -ffunction-sections
CFLAGS    += -I$(AM_HOME)/am/src/riscv-runner/include
ifeq ($(PLATFORM),npc)
AM_SRCS += riscv-runner/start-npc.S
LDSCRIPTS += $(AM_HOME)/scripts/platform/npc-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/npc.ld
LDFLAGS += --defsym=__am_ram_base=$(CONFIG_MEMORY_RAM_BASE)
LDFLAGS += --defsym=__am_ram_size=$(CONFIG_MEMORY_RAM_SIZE)
CFLAGS += -DAM_STANDALONE=1
else
AM_SRCS += riscv-runner/start.S riscv-runner/bootloader.c
LDSCRIPTS += $(AM_HOME)/scripts/platform/riscv-runner-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/riscv-runner.ld
LDFLAGS   += --defsym=__am_image_load_base=$(CONFIG_IMAGE_LOAD_BASE)
LDFLAGS   += --defsym=__am_image_max_size=$(CONFIG_IMAGE_MAX_SIZE)
LDFLAGS   += --defsym=__am_reset_vector=$(CONFIG_RESET_VECTOR)
LDFLAGS   += --defsym=__am_sram_base=$(CONFIG_MEMORY_SRAM_BASE)
LDFLAGS   += --defsym=__am_sram_size=$(CONFIG_MEMORY_SRAM_SIZE)
LDFLAGS   += --defsym=__am_sdram_base=$(CONFIG_MEMORY_SDRAM_BASE)
LDFLAGS   += --defsym=__am_sdram_size=$(CONFIG_MEMORY_SDRAM_SIZE)
LDFLAGS   += --gc-sections -e _start

endif
LDFLAGS += --gc-sections -e _start

# ARCH 固定为 runner，切换契约时对象目录本身不会改变。内容稳定的构建戳
# 覆盖全部已消费字段，确保配置改变后重编译，同时避免无变化刷新 mtime。
RUNNER_CONTRACT_STAMP := $(DST_DIR)/.runner-contract
RUNNER_LOCAL_CONTRACT_DIR := $(DST_DIR)/contract
RUNNER_LOCAL_CONTRACT_H := $(RUNNER_LOCAL_CONTRACT_DIR)/rv_contract.h

CFLAGS += -I$(RUNNER_LOCAL_CONTRACT_DIR)

$(RUNNER_LOCAL_CONTRACT_H): $(RUNNER_CONTRACT_H) FORCE
	@mkdir -p $(dir $@)
	@if [ ! -f $@ ] || ! cmp -s $< $@; then cp $< $@; fi

$(RUNNER_CONTRACT_STAMP): FORCE
	@mkdir -p $(dir $@)
	@current=; test ! -f $@ || IFS= read -r current < $@; \
	if [ "$$current" != "$(RUNNER_CONTRACT_FINGERPRINT)" ]; then \
	  printf '%s\n' '$(RUNNER_CONTRACT_FINGERPRINT)' > $@; \
	fi

PLATFORM_DEPS += $(RUNNER_CONTRACT_STAMP) $(RUNNER_LOCAL_CONTRACT_H)

include $(AM_HOME)/scripts/platform/npc.mk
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

# 运行由 riscv-runner 执行；AM 只传入模型选择和生成的镜像，具体执行参数
# 由 riscv-runner 统一生成。
INSTTRACE ?=
MTRACE ?=

run: image
	$(MAKE) -C $(RISCV_RUNNER_HOME) run PLATFORM=$(PLATFORM) IMAGE="$(RUN_IMAGE)" \
	  LOG_DIR="$(RUNNER_LOG_DIR)" DUT="$(DUT)" REF="$(REF)" \
	  WAVE="$(WAVE)" INSTTRACE="$(INSTTRACE)" MTRACE="$(MTRACE)"

# wave 只打开已有 FST；文件缺失时由 make 的真实前置依赖直接报错。
wave: $(WAVE_FILE)
	$(MAKE) -C $(RISCV_RUNNER_HOME) wave \
	  DUT="$(DUT)" \
	  WAVE_FILE="$(WAVE_FILE)" \
	  $(if $(strip $(WAVE_SCRIPT)),WAVE_SCRIPT="$(WAVE_SCRIPT)") \
	  SURFER="$(SURFER)"

.PHONY: insert-arg wave
