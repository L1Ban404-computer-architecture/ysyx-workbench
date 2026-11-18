# AbstractMachine 通用构建规则。
#
# 本文件通常由用户程序、am、klib 的 Makefile include。include 方负责
# 提供 NAME、SRCS、ISA、PLATFORM；ARCH 是 ISA-PLATFORM 的组合写法，
# 并统一提供 archive/image/run/clean 等构建目标。
AM_MAKEFILE := $(lastword $(MAKEFILE_LIST))
AM_HOME ?= $(abspath $(dir $(AM_MAKEFILE)))
include $(AM_HOME)/scripts/arch.mk
ISA ?= riscv32e
PLATFORM ?= npc
ifeq ($(filter $(ISA),riscv32e riscv32),)
$(error ISA must be riscv32e or riscv32)
endif
ifeq ($(filter $(PLATFORM),npc ysyxsoc),)
$(error PLATFORM must be npc or ysyxsoc)
endif
BUILD_KEY := $(ISA)-$(PLATFORM)

.DEFAULT_GOAL := image

# 不改写 MAKECMDGOALS，只派生一个本地 GOALS 变量。这样 make 的原始目标
# 语义保持不变，同时无显式目标时仍默认构建 image。
GOALS := $(if $(MAKECMDGOALS),$(MAKECMDGOALS),$(.DEFAULT_GOAL))
HOUSEKEEPING_GOALS := clean clean-all print-image
BUILD_GOALS := $(filter-out $(HOUSEKEEPING_GOALS),$(GOALS))

ifneq ($(BUILD_GOALS),)
ifeq ($(AM_RECURSIVE),)
$(info # Building $(NAME)-$(GOALS) [$(BUILD_KEY)])
endif
endif

# 输出路径约定：
#   build/$(BUILD_KEY)/...            保存中间对象和依赖文件
#   build/$(NAME)-$(BUILD_KEY).a      archive 目标
#   build/$(NAME)-$(BUILD_KEY).elf    image 链接出的 ELF
WORK_DIR := $(CURDIR)
DST_DIR := $(WORK_DIR)/build/$(BUILD_KEY)
IMAGE_REL := build/$(NAME)-$(BUILD_KEY)
IMAGE := $(abspath $(IMAGE_REL))
ARCHIVE := $(WORK_DIR)/build/$(NAME)-$(BUILD_KEY).a

# 清理和镜像路径查询不需要生成平台配置。
ifneq ($(BUILD_GOALS),)
include $(AM_HOME)/scripts/isa/$(ISA).mk
include $(AM_HOME)/scripts/platform/$(PLATFORM).mk
endif

# archive 和 image 共用调用方与平台脚本提供的对象文件。
OBJS := $(addprefix $(DST_DIR)/,$(addsuffix .o,$(basename $(SRCS))))
DEPFILES := $(sort $(OBJS:.o=.d))

# image 默认链接 am 和 klib；构建 am/klib 自身的 archive 时过滤掉自己，
# 避免递归依赖自身。额外库可由调用方通过 LIBS 追加。
DEFAULT_LIBS := am klib
IMAGE_LIBS := $(filter-out $(NAME),$(sort $(LIBS) $(DEFAULT_LIBS)))
LIB_ARCHIVES := $(foreach lib,$(IMAGE_LIBS),$(AM_HOME)/$(lib)/build/$(lib)-$(BUILD_KEY).a)
EXTRA_LINKAGE := $(LINKAGE)
IMAGE_LINKAGE := $(OBJS) $(LIB_ARCHIVES) $(EXTRA_LINKAGE)

# CROSS_COMPILE 由 ISA 脚本设置，默认为 riscv64-linux-gnu-。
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

# 将 ISA/platform 名称正规化为预处理宏标识符。
make_identifier = $(shell echo $(1) | tr a-z- A-Z_)
ARCH_H ?= arch/$(BUILD_KEY).h
CFLAGS += -O2 -MMD -MP -Wall $(INCFLAGS) \
          -D__ISA__=\"$(ISA)\" -D__ISA_$(call make_identifier,$(ISA))__ \
          -D__ARCH__=$(BUILD_KEY) -D__ARCH_$(call make_identifier,$(BUILD_KEY))__ \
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

# 通用编译规则。对象文件路径由 OBJS 统一映射，因此用户程序、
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

# 先生成完整归档，再原子替换，供其他进程安全读取。
$(ARCHIVE): $(OBJS)
	@echo + AR "->" $(shell realpath $@ --relative-to .)
	@set -e; tmp="$@.$$$$.tmp"; \
	  trap 'rm -f "$$tmp"' EXIT; \
	  $(AR) rcs "$$tmp" $^; \
	  mv "$$tmp" "$@"

# 多个应用共用 am/klib 的对象和归档。按库目录加锁，避免并行应用重复写入。
define LIB_ARCHIVE_RULE
$(AM_HOME)/$(1)/build/$(1)-$(BUILD_KEY).a: FORCE
	@flock "$(AM_HOME)/$(1)" $$(MAKE) -s -C "$(AM_HOME)/$(1)" archive \
	  ISA=$(ISA) PLATFORM=$(PLATFORM) AM_HOME=$(AM_HOME) AM_RECURSIVE=1
endef

$(foreach lib,$(IMAGE_LIBS),$(eval $(call LIB_ARCHIVE_RULE,$(lib))))

# image-dep 负责生成 ELF；平台脚本可以继续给 image 目标追加打包步骤，
# 例如裸机平台在 ELF 后额外生成 .bin。
AM_BUILD_RULES := $(AM_HOME)/Makefile $(filter $(AM_HOME)/scripts/%,$(MAKEFILE_LIST))
$(OBJS): $(PLATFORM_DEPS) $(AM_BUILD_RULES)

$(IMAGE).elf: $(IMAGE_LINKAGE) $(LINKER_SCRIPTS) $(PLATFORM_DEPS)
	@echo \# Creating image [$(BUILD_KEY)]
	@echo + LD "->" $(IMAGE_REL).elf
	@$(LD) $(LDFLAGS) -o $@ --start-group $(IMAGE_LINKAGE) --end-group

image: image-dep
image-dep: $(IMAGE).elf
archive: $(ARCHIVE)

# Print the final image path without building it.
print-image:
	@printf '%s\n' "$(IMAGE).bin"

clean:
	rm -rf $(WORK_DIR)/build/

CLEAN_ALL := $(dir $(shell find . -mindepth 2 -name Makefile -not -path './.git/*'))
clean-all: $(CLEAN_ALL) clean
$(CLEAN_ALL):
	-@$(MAKE) -s -C $@ clean

FORCE:

.PHONY: image image-dep archive print-image clean clean-all FORCE $(CLEAN_ALL)

# 依赖文件由 -MMD 生成；首次构建前不存在，因此使用 -include。
-include $(DEPFILES)
