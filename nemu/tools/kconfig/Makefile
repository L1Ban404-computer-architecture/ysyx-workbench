# Legacy CI entry; the tool and configuration remain owned by platform.
.DEFAULT_GOAL := all
PLATFORM_HOME := $(abspath ../../../platform)
CONF := $(PLATFORM_HOME)/tools/kconfig/build/conf
TARGET := build/conf
NAME ?= conf
ifneq ($(NAME),conf)
$(error use the platform directory for other Kconfig tools)
endif

all: $(TARGET)

$(CONF):
	$(MAKE) -C $(PLATFORM_HOME) $(CONF)

$(TARGET): conf.sh Makefile $(CONF)
	@mkdir -p $(@D)
	@cp $< $@
	@chmod +x $@

clean:
	rm -rf build

.PHONY: all clean
