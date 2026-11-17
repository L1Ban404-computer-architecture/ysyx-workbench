# =============================================================================
# NVBoard 图形前端
#
# 由根 Makefile 无条件 include。负责加入 NVBoard 前端、生成 externalPins
# 绑定代码、构建上游 PIC 静态库，并追加 SDL 依赖。
# =============================================================================

# -----------------------------------------------------------------------------
# 当前工程的 NVBoard 前端与编译接口
# -----------------------------------------------------------------------------
SOC_CPP_SRCS += src/board/nvboard.cpp

# YSYX_SOC_NVBOARD_HOME 是运行时未显式设置 NVBOARD_HOME 时的资源回退路径。
override CPPFLAGS += \
	-DYSYX_SOC_NVBOARD_HOME=\"$(NVBOARD_HOME)\" \
	-I$(NVBOARD_HOME)/usr/include
override CXXFLAGS += $(shell sdl2-config --cflags)

# -----------------------------------------------------------------------------
# 自动引脚绑定与上游 NVBoard 静态库
# -----------------------------------------------------------------------------
# 官方脚本根据 NXDC 生成 nvboard_bind_all_pins(Vtop*)。生成源码属于构建
# 产物，放入 build/generated/，不会污染源码目录。
NVBOARD_CONSTRAINT := constr/ysyxSoCFull.nxdc
NVBOARD_AUTO_BIND := $(GENERATED_DIR)/nvboard_bind.cpp
NVBOARD_AUTO_BIND_OBJ := $(OBJ_DIR)/generated/nvboard_bind.o
NVBOARD_SRC_DIR := $(NVBOARD_HOME)/src
NVBOARD_SRCS := $(sort $(wildcard $(NVBOARD_SRC_DIR)/*.cpp))
NVBOARD_OBJ_DIR := $(BUILD_DIR)/nvboard/obj
NVBOARD_OBJS := $(patsubst $(NVBOARD_SRC_DIR)/%.cpp,$(NVBOARD_OBJ_DIR)/%.o,$(NVBOARD_SRCS))
NVBOARD_ARCHIVE := $(BUILD_DIR)/nvboard/nvboard.a
NVBOARD_DEPS := $(NVBOARD_OBJS:.o=.d)

# 上游 NVBoard 含有历史告警，本项目自己的代码仍保持 -Werror；只在编译
# 上游源文件时过滤该选项。所有对象均使用 -fPIC，才能安全进入 soc.so。
NVBOARD_CXXFLAGS = $(filter-out -Werror,$(CXXFLAGS))

# EXTRA_* 与 LINK_DEPS 是交给 mk/library.mk 的扩展点。静态库必须位于使用
# 其符号的对象之后，因此同时作为链接输入和显式目标依赖追加。
EXTRA_OBJS += $(NVBOARD_AUTO_BIND_OBJ)
EXTRA_DEPS += $(NVBOARD_AUTO_BIND_OBJ:.o=.d) $(NVBOARD_DEPS)
LINK_DEPS += $(NVBOARD_ARCHIVE) $(NVBOARD_AUTO_BIND_OBJ)
override LDLIBS += \
	$(NVBOARD_ARCHIVE) \
	$(shell sdl2-config --libs) \
	-lSDL2_image \
	-lSDL2_ttf

# 绑定代码依赖配置指纹，避免模式切换时旧 Vtop 成员继续被编译。
$(NVBOARD_AUTO_BIND): $$(BUILD_CONFIG_STAMP) $(NVBOARD_CONSTRAINT) \
		$(NVBOARD_HOME)/scripts/auto_pin_bind.py $(NVBOARD_HOME)/board/N4
	@echo + BIND $@
	@mkdir -p $(dir $@)
	NVBOARD_HOME=$(NVBOARD_HOME) python3 \
		$(NVBOARD_HOME)/scripts/auto_pin_bind.py $(NVBOARD_CONSTRAINT) $@

# 生成的绑定代码包含 Vtop.h，因此必须等待 Verilator 模型生成。
$(NVBOARD_AUTO_BIND_OBJ): $(NVBOARD_AUTO_BIND) $(VERILATED_MODEL_LIB) \
		$$(BUILD_CONFIG_STAMP) $(MAKE_FRAGMENTS)
	@echo + CXX $<
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

# NVBoard 子模块保持只读；其对象和归档全部写入根工程 build/nvboard/。
$(NVBOARD_OBJ_DIR)/%.o: $(NVBOARD_SRC_DIR)/%.cpp \
		$$(BUILD_CONFIG_STAMP) $(MAKE_FRAGMENTS)
	@echo + CXX NVBoard/$*.cpp
	@mkdir -p $(dir $@)
	$(CXX) -I$(NVBOARD_HOME)/include $(NVBOARD_CXXFLAGS) -c -o $@ $<

# 归档只包含本次以项目统一 flags 生成的 PIC 对象，不复用子模块自身 build。
$(NVBOARD_ARCHIVE): $(NVBOARD_OBJS)
	@echo + AR $@
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^
