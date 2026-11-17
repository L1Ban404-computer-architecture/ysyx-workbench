# ysyxSoC: boot from Flash, relocate through SRAM into SDRAM.
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
include $(AM_HOME)/scripts/platform/common.mk

ifneq ($(CONFIG_PLATFORM_YSYXSOC),y)
$(error PLATFORM=ysyxsoc requires the ysyxSoC platform configuration)
endif

AM_SRCS += platform/start-ysyxsoc.S platform/bootloader.c
LDSCRIPTS += $(AM_HOME)/scripts/platform/ysyxsoc-memory.ld
LDSCRIPTS_AFTER += $(AM_HOME)/scripts/platform/ysyxsoc.ld
LDFLAGS += --defsym=__am_image_load_base=$(CONFIG_IMAGE_LOAD_BASE) \
           --defsym=__am_image_max_size=$(CONFIG_IMAGE_MAX_SIZE) \
           --defsym=__am_reset_vector=$(CONFIG_RESET_VECTOR) \
           --defsym=__am_sram_base=$(CONFIG_MEMORY_SRAM_BASE) \
           --defsym=__am_sram_size=$(CONFIG_MEMORY_SRAM_SIZE) \
           --defsym=__am_sdram_base=$(CONFIG_MEMORY_SDRAM_BASE) \
           --defsym=__am_sdram_size=$(CONFIG_MEMORY_SDRAM_SIZE)
