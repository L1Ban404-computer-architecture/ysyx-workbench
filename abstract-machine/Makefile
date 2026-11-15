# AbstractMachine 通用构建规则。
#
# 本文件通常由用户程序、am、klib 的 Makefile include。include 方负责
# 提供 NAME、SRCS、ARCH 等项目变量；本文件根据 ARCH 装入对应架构脚本，
# 并统一提供 archive/image/run/clean 等目标。
AM_MAKEFILE := $(lastword $(MAKEFILE_LIST))

.DEFAULT_GOAL := image

# 不改写 MAKECMDGOALS，只派生一个本地 GOALS 变量。这样 make 的原始目标
# 语义保持不变，同时无显式目标时仍默认构建 image。
GOALS := $(if $(MAKECMDGOALS),$(MAKECMDGOALS),$(.DEFAULT_GOAL))
HOUSEKEEPING_GOALS := clean clean-all html
BUILD_GOALS := $(filter-out $(HOUSEKEEPING_GOALS),$(GOALS))

ifneq ($(BUILD_GOALS),)
ifeq ($(AM_RECURSIVE),)
$(info # Building $(NAME)-$(GOALS) [$(ARCH)])
endif
endif

# 输出路径约定：
#   build/$(ARCH)/...            保存中间对象和依赖文件
#   build/$(NAME)-$(ARCH).a      archive 目标
#   build/$(NAME)-$(ARCH).elf    image 链接出的 ELF
WORK_DIR := $(CURDIR)
DST_DIR := $(WORK_DIR)/build/$(ARCH)
IMAGE_REL := build/$(NAME)-$(ARCH)
IMAGE := $(abspath $(IMAGE_REL))
ARCHIVE := $(WORK_DIR)/build/$(NAME)-$(ARCH).a

# clean/html 等 housekeeping 目标不需要架构配置，也不应因为 ARCH 缺失而失败。
ifneq ($(BUILD_GOALS),)
include $(AM_HOME)/scripts/$(ARCH).mk
endif

# include 架构脚本后冻结调用方给出的源码。后续按目标派生源码集合，
# 避免 archive 和 image 互相污染。
BASE_SRCS := $(SRCS)

# ramdisk 是最终镜像的一部分，不属于库 archive。
ifneq ($(strip $(diskfilelist)),)
RAMDISK_SRC := build/$(NAME).ramdisk.c
IMAGE_EXTRA_SRCS += $(RAMDISK_SRC)

$(RAMDISK_SRC): $(diskfilelist)
	@mkdir -p $(dir $@)
	@python3 $(AM_HOME)/tools/gen-ramdisk.py $@ $<
endif

ARCHIVE_SRCS := $(BASE_SRCS)
IMAGE_SRCS := $(BASE_SRCS) $(IMAGE_EXTRA_SRCS)

# 将源码路径映射到 build/$(ARCH) 下的对象路径，并保留源目录结构。
source_to_object = $(addprefix $(DST_DIR)/,$(addsuffix .o,$(basename $(1))))
ARCHIVE_OBJS := $(call source_to_object,$(ARCHIVE_SRCS))
IMAGE_OBJS := $(call source_to_object,$(IMAGE_SRCS))
DEPFILES := $(sort $(ARCHIVE_OBJS:.o=.d) $(IMAGE_OBJS:.o=.d))

# image 默认链接 am 和 klib；构建 am/klib 自身的 archive 时过滤掉自己，
# 避免递归依赖自身。额外库可由调用方通过 LIBS 追加。
DEFAULT_LIBS := am klib
IMAGE_LIBS := $(filter-out $(NAME),$(sort $(LIBS) $(DEFAULT_LIBS)))
LIB_ARCHIVES := $(foreach lib,$(IMAGE_LIBS),$(AM_HOME)/$(lib)/build/$(lib)-$(ARCH).a)
EXTRA_LINKAGE := $(LINKAGE)
IMAGE_LINKAGE := $(IMAGE_OBJS) $(LIB_ARCHIVES) $(EXTRA_LINKAGE)

# CROSS_COMPILE 由架构脚本设置；native 为空，RISC-V 为 riscv64-linux-gnu-。
AS := $(CROSS_COMPILE)gcc
CC := $(CROSS_COMPILE)gcc
CXX := $(CROSS_COMPILE)g++
LD := $(CROSS_COMPILE)ld
AR := $(CROSS_COMPILE)ar
OBJDUMP := $(CROSS_COMPILE)objdump
OBJCOPY := $(CROSS_COMPILE)objcopy
READELF := $(CROSS_COMPILE)readelf

# include 搜索路径由当前项目、依赖库和架构/平台脚本共同组成。
INC_PATH += $(WORK_DIR)/include $(addsuffix /include,$(addprefix $(AM_HOME)/,$(IMAGE_LIBS)))
INCFLAGS += $(addprefix -I, $(INC_PATH))

# 生成预处理宏名时将 rv32i 这类名字正规化为 RV32I。
make_identifier = $(shell echo $(1) | tr a-z- A-Z_)
ARCH_H ?= arch/$(ARCH).h
CFLAGS += -O2 -MMD -MP -Wall $(INCFLAGS) \
          -D__ISA__=\"$(ISA)\" -D__ISA_$(call make_identifier,$(ISA))__ \
          -D__ARCH__=$(ARCH) -D__ARCH_$(call make_identifier,$(ARCH))__ \
          -D__PLATFORM__=$(PLATFORM) -D__PLATFORM_$(call make_identifier,$(PLATFORM))__ \
          -DARCH_H=\"$(ARCH_H)\" \
          -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector \
          -Wno-main -U_FORTIFY_SOURCE -fvisibility=hidden
CXXFLAGS += $(CFLAGS) -ffreestanding -fno-rtti -fno-exceptions
ASFLAGS += -MMD -MP $(INCFLAGS)
# INSERT 扩展脚本必须在被插入的 SECTIONS 脚本之前解析；平台可用
# LDSCRIPTS_AFTER 将主布局放在消费者扩展之后，同时用 LDSCRIPTS 提供前导定义。
LINKER_SCRIPTS := $(strip $(LDSCRIPTS) $(EXTRA_LDSCRIPTS) $(LDSCRIPTS_AFTER))
LDFLAGS += -z noexecstack $(addprefix -T, $(LINKER_SCRIPTS))

# 通用编译规则。对象文件路径由 source_to_object 统一映射，因此用户程序、
# am、klib 都可以复用同一套模式规则。
$(DST_DIR)/%.o: %.c
	@mkdir -p $(dir $@) && echo + CC $<
	@$(CC) -std=gnu11 $(CFLAGS) -c -o $@ $(realpath $<)

$(DST_DIR)/%.o: %.cc
	@mkdir -p $(dir $@) && echo + CXX $<
	@$(CXX) -std=c++17 $(CXXFLAGS) -c -o $@ $(realpath $<)

$(DST_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@) && echo + CXX $<
	@$(CXX) -std=c++17 $(CXXFLAGS) -c -o $@ $(realpath $<)

$(DST_DIR)/%.o: %.S
	@mkdir -p $(dir $@) && echo + AS $<
	@$(AS) $(ASFLAGS) -c -o $@ $(realpath $<)

# archive 只打包本项目对象，不触发 am/klib 等依赖库构建。
$(ARCHIVE): $(ARCHIVE_OBJS)
	@echo + AR "->" $(shell realpath $@ --relative-to .)
	@$(AR) rcs $@ $^

# image 需要的库通过递归 make 构建为 archive。规则始终存在；
# 是否触发由 image 的依赖图决定，而不是由 MAKECMDGOALS 条件分支决定。
define LIB_ARCHIVE_RULE
$(AM_HOME)/$(1)/build/$(1)-$(ARCH).a: FORCE
	@$$(MAKE) -s -C $(AM_HOME)/$(1) archive ARCH=$(ARCH) AM_HOME=$(AM_HOME) AM_RECURSIVE=1
endef

$(foreach lib,$(IMAGE_LIBS),$(eval $(call LIB_ARCHIVE_RULE,$(lib))))

# image-dep 负责生成 ELF；平台脚本可以继续给 image 目标追加打包步骤，
# 例如 runner 平台在 ELF 后额外生成 .bin。
AM_BUILD_RULES := $(AM_HOME)/Makefile $(filter $(AM_HOME)/scripts/%,$(MAKEFILE_LIST))
$(ARCHIVE_OBJS) $(IMAGE_OBJS): $(PLATFORM_DEPS) $(AM_BUILD_RULES)

$(IMAGE).elf: $(IMAGE_LINKAGE) $(LINKER_SCRIPTS) $(PLATFORM_DEPS)
	@echo \# Creating image [$(ARCH)]
	@echo + LD "->" $(IMAGE_REL).elf
ifneq ($(filter $(ARCH),native),)
	@$(CXX) -o $@ -Wl,--whole-archive $(IMAGE_LINKAGE) -Wl,-no-whole-archive $(LDFLAGS_CXX)
else
	@$(LD) $(LDFLAGS) -o $@ --start-group $(IMAGE_LINKAGE) --end-group
endif

image: image-dep
image-dep: $(IMAGE).elf
archive: $(ARCHIVE)

# 辅助目标。
html:
	@cat $(AM_MAKEFILE) | sed 's/^\([^#]\)/    \1/g' | markdown_py > Makefile.html

clean:
	rm -rf Makefile.html $(WORK_DIR)/build/

CLEAN_ALL := $(dir $(shell find . -mindepth 2 -name Makefile -not -path './.git/*'))
clean-all: $(CLEAN_ALL) clean
$(CLEAN_ALL):
	-@$(MAKE) -s -C $@ clean

FORCE:

.PHONY: image image-dep archive run html clean clean-all FORCE $(CLEAN_ALL)

# 依赖文件由 -MMD 生成；首次构建前不存在，因此使用 -include。
-include $(DEPFILES)
