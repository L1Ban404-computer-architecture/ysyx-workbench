AM_SRCS := riscv/ysyxsoc/start.S \
           riscv/ysyxsoc/cte.c \
           riscv/ysyxsoc/trap.S \
           riscv/ysyxsoc/bootloader.c \
           platform/dummy/vme.c \
           platform/dummy/mpe.c

AM_SRCS += riscv/ysyxsoc/trm.c \
           riscv/ysyxsoc/timer.c \

AM_SRCS += riscv/ysyxsoc/ioe/ioe.c \
           riscv/ysyxsoc/ioe/input.c \
           riscv/ysyxsoc/ioe/spi.c \
           riscv/ysyxsoc/ioe/flash.c \
           riscv/ysyxsoc/ioe/uart.c \
           riscv/ysyxsoc/ioe/key.c \

CFLAGS  += -DISA_H=\"riscv/riscv.h\"

CFLAGS    += -fdata-sections -ffunction-sections
LDSCRIPTS += $(AM_HOME)/scripts/soclinker.ld
LDFLAGS   += --gc-sections
NPCFLAGS += -e $(IMAGE).elf
NPCFLAGS += -l $(shell dirname $(IMAGE).elf)/NPC-log.txt
NPCFLAGS += -t $(shell dirname $(IMAGE).elf)/NPC-trace.txt
NPCFLAGS += -w $(shell dirname $(IMAGE).elf)/NPC-wave.fst

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

run: insert-arg
	$(MAKE) -C $(NPC_HOME) ISA=$(ISA) run ARGS="$(NPCFLAGS)" CXXFLAGS=-DUSE_BIN IMG=$(IMAGE).bin -j

gdb: insert-arg
	$(MAKE) -C $(NPC_HOME) ISA=$(ISA) gdb ARGS="$(NPCFLAGS)" CXXFLAGS=-DUSE_BIN IMG=$(IMAGE).bin -j

.PHONY: insert-arg
