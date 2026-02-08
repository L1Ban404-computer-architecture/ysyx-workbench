AM_SRCS := riscv/npc/start.S \
           riscv/npc/cte.c \
           riscv/npc/trap.S \
           platform/dummy/vme.c \
           platform/dummy/mpe.c

AM_SRCS += riscv/npc/trm.c \
           riscv/npc/ioe.c \
           riscv/npc/timer.c \
           riscv/npc/input.c \

# 复用nemu的device代码
# AM_SRCS += platform/nemu/trm.c \
#            platform/nemu/ioe/ioe.c \
#            platform/nemu/ioe/timer.c \
#            platform/nemu/ioe/input.c \
#            platform/nemu/ioe/gpu.c \
#            platform/nemu/ioe/audio.c \
#            platform/nemu/ioe/disk.c
# CFLAGS  += -I$(AM_HOME)/am/src/platform/nemu/include
CFLAGS  += -DISA_H=\"riscv/riscv.h\"

CFLAGS    += -fdata-sections -ffunction-sections
LDSCRIPTS += $(AM_HOME)/scripts/linker.ld
LDFLAGS   += --defsym=_pmem_start=0x80000000 --defsym=_entry_offset=0x0
LDFLAGS   += --gc-sections -e _start
NPCFLAGS += -e $(IMAGE).elf
NPCFLAGS += -l $(shell dirname $(IMAGE).elf)/NPC-log.txt
NPCFLAGS += -t $(shell dirname $(IMAGE).elf)/NPC-trace.txt
NPCFLAGS += -w $(shell dirname $(IMAGE).elf)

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
	$(MAKE) -C $(NPC_HOME) ISA=$(ISA) run ARGS="$(NPCFLAGS)" IMG=$(IMAGE).bin -j

gdb: insert-arg
	$(MAKE) -C $(NPC_HOME) ISA=$(ISA) gdb ARGS="$(NPCFLAGS)" IMG=$(IMAGE).bin -j

.PHONY: insert-arg
