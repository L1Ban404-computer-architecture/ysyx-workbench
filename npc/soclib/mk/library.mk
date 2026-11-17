# =============================================================================
# C++ 动态库
#
# 本模块在所有可选 mk 文件加载完成后执行，因此看到最终源码列表、flags、
# 链接库和额外生成对象。它负责配置指纹、通用编译、最终链接和用户目标。
# =============================================================================

# -----------------------------------------------------------------------------
# 对象与自动依赖文件
# -----------------------------------------------------------------------------
# 对象路径保留源码相对目录，例如 src/model/model.cpp 对应
# build/obj/src/model/model.o，避免不同子系统同名文件发生冲突。
SOC_CPP_OBJS := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SOC_CPP_SRCS))
SOC_CPP_DEPS := $(SOC_CPP_OBJS:.o=.d)
ALL_OBJS := $(SOC_CPP_OBJS) $(EXTRA_OBJS)
ALL_DEPS := $(SOC_CPP_DEPS) $(EXTRA_DEPS)

# -----------------------------------------------------------------------------
# 构建配置指纹
# -----------------------------------------------------------------------------
# GNU Make 默认只比较文件时间，不会因命令行模式、工具版本或 flags 改变而
# 自动重编。这里把所有会改变二进制语义的输入哈希到 stamp 文件名：
#
#   - WAVE/RTL_TOP 和最终源码列表；
#   - 编译器、Verilator 及其版本；
#   - 完整 CPPFLAGS/CXXFLAGS/LDFLAGS/LDLIBS；
#   - runner ABI/平台契约与全部 Make 模块内容。
#
# 指纹变化后新的 stamp 不存在，清理规则会删除可再生中间产物，从而避免
# 不同顶层或波形模式的对象被混合链接。
VERILATOR_VERSION := $(shell $(VERILATOR) --version 2>/dev/null)
CXX_VERSION := $(shell $(CXX) --version 2>/dev/null | head -1)
BUILD_CONFIG_HASH := $(shell \
	{ \
		printf '%s\n' \
			'WAVE=$(WAVE)' \
			'RTL_TOP=$(RTL_TOP)' \
			'SOC_CPP_SRCS=$(SOC_CPP_SRCS)' \
			'RISCV_CORE_HOME=$(RISCV_CORE_HOME)' \
			'CXX=$(CXX)' \
			'CXX_VERSION=$(CXX_VERSION)' \
			'VERILATOR=$(VERILATOR)' \
			'VERILATOR_VERSION=$(VERILATOR_VERSION)' \
			'CPPFLAGS=$(CPPFLAGS)' \
			'CXXFLAGS=$(CXXFLAGS)' \
			'LDFLAGS=$(LDFLAGS)' \
			'LDLIBS=$(LDLIBS)' \
			'VERILATOR_FLAGS=$(VERILATOR_FLAGS)'; \
		sha256sum $(RUNNER_REQUIRED_FILES) $(MAKE_FRAGMENTS); \
		} | sha256sum | cut -d' ' -f1)
BUILD_CONFIG_STAMP := $(BUILD_DIR)/.build-config-$(BUILD_CONFIG_HASH)

# -----------------------------------------------------------------------------
# 用户入口
# -----------------------------------------------------------------------------
.PHONY: build clean

# 默认只生成 runner 可加载的 build/soc.so。
build: $(TARGET)

# 只删除当前工程 build/ 下的可再生产物，不修改源码、子模块或程序镜像。
$(BUILD_CONFIG_STAMP):
	@mkdir -p $(BUILD_DIR)
	@rm -rf $(OBJ_DIR) $(VERILATOR_DIR) $(BUILD_DIR)/nvboard $(GENERATED_DIR)
	@rm -f $(BUILD_DIR)/.build-config-*
	@touch $@

# -----------------------------------------------------------------------------
# 编译与链接
# -----------------------------------------------------------------------------
# 通用规则覆盖 api/model/verilator/board 源码。所有对象等待 Vtop，是因为
# NVBoard/Probe/Backend 包含生成头，统一依赖也让并行构建顺序保持简单可靠。
$(OBJ_DIR)/%.o: %.cpp $(VERILATED_MODEL_LIB) \
		$(BUILD_CONFIG_STAMP) $(MAKE_FRAGMENTS)
	@echo + CXX $<
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

# 版本脚本和默认隐藏策略共同保证只导出 runner ABI。--no-undefined 已在
# config.mk 设置，因此 NVBoard、DPI 或第三方库缺失会在这里立即失败。
$(TARGET): $(ALL_OBJS) $(VERILATED_LIBS) $(BUILD_CONFIG_STAMP) \
		$(LINK_DEPS) $(EXPORT_MAP) $(MAKE_FRAGMENTS)
	@echo + LD $@
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) -o $@ $(ALL_OBJS) $(VERILATED_LIBS) $(LDLIBS)

clean:
	-rm -rf $(BUILD_DIR)

# 编译器通过 -MMD/-MP 生成头文件依赖。首次构建时文件尚不存在，-include
# 可同时兼容首次构建和后续增量构建。
-include $(ALL_DEPS)
