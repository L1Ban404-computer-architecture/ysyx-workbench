# CI-only aliases. The AM implementation uses ISA and PLATFORM exclusively.
ifneq ($(strip $(ARCH)),)
CI_ISA_riscv32e-npc := riscv32e
CI_PLATFORM_riscv32e-npc := core
CI_ISA_riscv32e-ysyxsoc := riscv32e
CI_PLATFORM_riscv32e-ysyxsoc := soc
ifeq ($(CI_ISA_$(ARCH)),)
$(error unsupported CI ARCH=$(ARCH); use ISA=riscv32e|riscv32 PLATFORM=core|soc)
endif
ifneq ($(strip $(ISA)),)
ifneq ($(ISA),$(CI_ISA_$(ARCH)))
$(error ISA conflicts with CI ARCH)
endif
endif
ifneq ($(strip $(PLATFORM)),)
ifneq ($(PLATFORM),$(CI_PLATFORM_$(ARCH)))
$(error PLATFORM conflicts with CI ARCH)
endif
endif
ISA := $(CI_ISA_$(ARCH))
PLATFORM := $(CI_PLATFORM_$(ARCH))
IMAGE_TAG := $(ARCH)
endif
