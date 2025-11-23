deps_config := \
	../Kconfig_device \
	../Kconfig_memory \
	/home/ban/ysyx-workbench/physical-machine/Kconfig

include/config/auto.conf: \
	$(deps_config)


$(deps_config): ;
