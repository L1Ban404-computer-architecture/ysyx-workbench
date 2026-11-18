.DEFAULT_GOAL := prepare
PLATFORM ?= npc
ifeq ($(filter $(PLATFORM),npc ysyxsoc),)
$(error PLATFORM must be npc or ysyxsoc)
endif
ROOT := $(CURDIR)
CONF := $(ROOT)/tools/kconfig/build/conf
MCONF := $(ROOT)/tools/kconfig/build/mconf
CONFIG_FILE := $(ROOT)/configs/$(PLATFORM)/.config
ARGS = --platform "$(PLATFORM)" --platform-home "$(ROOT)" --config-file "$(CONFIG_FILE)" \
       --default-defconfig "$(ROOT)/configs/$(PLATFORM)_defconfig" --conf "$(CONF)"

# conf 和 mconf 共用 Kconfig 中间文件，串行构建以免并发生成解析器。
$(CONF):
	@flock "$(ROOT)/tools" $(MAKE) -s -j1 -C tools/kconfig NAME=conf
$(MCONF):
	@flock "$(ROOT)/tools" $(MAKE) -s -j1 -C tools/kconfig NAME=mconf
fixdep:
	@flock "$(ROOT)/tools" $(MAKE) -s -C tools/fixdep
prepare: $(CONF)
	@mkdir -p configs/$(PLATFORM)
	@flock configs/$(PLATFORM) python3 scripts/config.py sync $(ARGS)
generate: $(CONF)
	@test -n "$(OUT_DIR)" || { echo 'generate requires OUT_DIR=<consumer build directory>'; exit 2; }
	@mkdir -p configs/$(PLATFORM)
	@flock configs/$(PLATFORM) python3 scripts/config.py sync $(ARGS) --generated-dir "$(abspath $(OUT_DIR))"
menuconfig: $(CONF) $(MCONF)
	@mkdir -p configs/$(PLATFORM)
	@flock configs/$(PLATFORM) python3 scripts/config.py menuconfig $(ARGS) --mconf "$(MCONF)"
npc_defconfig ysyxsoc_defconfig: %_defconfig: $(CONF)
	@$(MAKE) reset-config PLATFORM=$*
reset-config: $(CONF)
	@mkdir -p configs/$(PLATFORM)
	@flock configs/$(PLATFORM) python3 scripts/config.py config $(ARGS) --defconfig "$(ROOT)/configs/$(PLATFORM)_defconfig"
clean:
	$(MAKE) -C tools/kconfig clean
	$(MAKE) -C tools/fixdep clean
.PHONY: prepare generate menuconfig fixdep npc_defconfig ysyxsoc_defconfig reset-config clean
