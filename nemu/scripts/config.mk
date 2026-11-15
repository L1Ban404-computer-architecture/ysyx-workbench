# Use the official NEMU configuration tools; guest platforms belong to runner.
CONF := $(NEMU_HOME)/tools/kconfig/build/conf
MCONF := $(NEMU_HOME)/tools/kconfig/build/mconf
FIXDEP := $(NEMU_HOME)/tools/fixdep/build/fixdep
-include $(NEMU_HOME)/include/config/auto.conf
HOST_CXXFLAGS := $(if $(filter y,$(CONFIG_HOST_DEBUG)),-g) $(if $(filter y,$(CONFIG_HOST_OPTIMIZE)),-O2,-O0)
$(CONF):
	@$(MAKE) -s -j1 -C $(NEMU_HOME)/tools/kconfig NAME=conf
$(MCONF):
	@$(MAKE) -s -j1 -C $(NEMU_HOME)/tools/kconfig NAME=mconf
$(FIXDEP):
	@$(MAKE) -s -C $(NEMU_HOME)/tools/fixdep
$(NEMU_HOME)/.config: $(CONF)
	@cd $(NEMU_HOME) && $(CONF) -s --olddefconfig Kconfig
$(NEMU_HOME)/include/config/auto.conf: $(NEMU_HOME)/Kconfig $(NEMU_HOME)/.config $(CONF)
	@cd $(NEMU_HOME) && $(CONF) -s --olddefconfig Kconfig
	@cd $(NEMU_HOME) && $(CONF) -s --syncconfig Kconfig
menuconfig: $(CONF) $(MCONF) $(FIXDEP)
	@cd $(NEMU_HOME) && $(MCONF) Kconfig && $(CONF) -s --syncconfig Kconfig
.PHONY: menuconfig
