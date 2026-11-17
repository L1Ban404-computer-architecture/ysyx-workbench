# ARCH is shorthand for the same ISA and PLATFORM used internally.
ifneq ($(strip $(ARCH)),)
ISA ?= $(word 1,$(subst -, ,$(ARCH)))
PLATFORM ?= $(word 2,$(subst -, ,$(ARCH)))
ifneq ($(ARCH),$(ISA)-$(PLATFORM))
$(error ARCH must be ISA-PLATFORM and agree with ISA and PLATFORM)
endif
endif
