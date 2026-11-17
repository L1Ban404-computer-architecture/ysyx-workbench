# Legacy CI entry; build the single platform-owned implementation.
.DEFAULT_GOAL := all
PLATFORM_HOME := $(abspath ../../../platform)
FIXDEP := $(PLATFORM_HOME)/tools/fixdep/build/fixdep
TARGET := build/fixdep

all: $(TARGET)

$(FIXDEP):
	$(MAKE) -C $(PLATFORM_HOME) fixdep

$(TARGET): $(FIXDEP)
	@mkdir -p $(@D)
	@cp $< $@

clean:
	rm -rf build

.PHONY: all clean
