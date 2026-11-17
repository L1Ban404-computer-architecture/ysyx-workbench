# NPC: RAM/UART, direct entry, no bootloader.
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
include $(AM_HOME)/scripts/platform/common.mk

ifneq ($(CONFIG_PLATFORM_NPC),y)
$(error PLATFORM=npc requires the NPC platform configuration)
endif

AM_SRCS += platform/start-npc.S
LDSCRIPTS += $(AM_HOME)/scripts/platform/npc-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/npc.ld
LDFLAGS += --defsym=__am_ram_base=$(CONFIG_MEMORY_RAM_BASE) \
           --defsym=__am_ram_size=$(CONFIG_MEMORY_RAM_SIZE) \
           --defsym=__am_image_load_base=$(CONFIG_IMAGE_LOAD_BASE) \
           --defsym=__am_reset_vector=$(CONFIG_RESET_VECTOR) \
           --defsym=__am_image_max_size=$(CONFIG_IMAGE_MAX_SIZE)
