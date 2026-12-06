# 复用 Verilator 代码生成与 runner 动态库链接规则。
WAVE ?=

MODEL_DIR := $(BUILD_DIR)/$(ISA)-$(MODEL_PLATFORM)
MODEL_SO := $(MODEL_DIR)/npc.so
MODEL_CONFIG := $(MODEL_DIR)/.config
MODEL_OPTIONS := WAVE=$(if $(filter 1,$(WAVE)),1,0) FAST_FLASH=$(if $(filter 1,$(FAST_FLASH)),1,0)
MODEL_EXPORTS := config/runner_api.map
MODEL_MAKEFILES := $(MAKEFILE_LIST)

VTOP_DIR := $(MODEL_DIR)/verilated
VTOP_HEADERS := $(addprefix $(VTOP_DIR)/,Vtop.h Vtop__Dpi.h Vtop___024root.h)
VTOP_ARCHIVES := $(addprefix $(VTOP_DIR)/,libVtop.a libverilated.a)
VERILATOR_ROOT ?= $(shell $(VERILATOR) -getenv VERILATOR_ROOT)
VTOP_FLAGS := --cc --sv --no-skip-identical --prefix Vtop --Mdir $(VTOP_DIR) \
	$(RTL_FLAGS) -CFLAGS -fPIC -Wno-UNOPTFLAT $(PLATFORM_VERILATOR_FLAGS)

MODEL_C_SOURCES := $(wildcard src/*/*.c)
MODEL_OBJECTS := $(MODEL_C_SOURCES:%.c=$(MODEL_DIR)/obj/%.o) \
	$(MODEL_DIR)/obj/src/verilator/bridge.o $(PLATFORM_OBJECTS)
MODEL_CPPFLAGS = -Iinclude -I$(RUNNER_INCLUDE) \
	-DCONFIG_XLEN=32 -DCONFIG_RVE=$(RVE) -DCONFIG_GPR_COUNT=$(if $(filter 1,$(RVE)),16,32) \
	$(PLATFORM_CPPFLAGS)
VTOP_CPPFLAGS = -I$(VTOP_DIR) -isystem $(VERILATOR_ROOT)/include -isystem $(VERILATOR_ROOT)/include/vltstd
MODEL_WARNINGS := -Wall -Wextra -Werror -MMD -MP -fPIC -fvisibility=hidden
MODEL_CXXFLAGS = -std=gnu++20 $(MODEL_WARNINGS) $(PLATFORM_CXXFLAGS)
MODEL_LDFLAGS := -shared -Wl,--version-script=$(MODEL_EXPORTS) $(PLATFORM_LDFLAGS)
MODEL_LDLIBS = $(PLATFORM_LDLIBS)

# 波形构建同时打开 RTL 跟踪、宿主 FST 写出和压缩库链接。
ifeq ($(WAVE),1)
VTOP_FLAGS += --trace-fst --trace-structs --trace-max-array 32
MODEL_CPPFLAGS += -DNPC_WAVE
MODEL_LDLIBS += -llz4 -lz
endif

build: $(MODEL_SO)

# 配置切换后重新生成 Verilator 模型及其静态库。
ifneq ($(file <$(MODEL_CONFIG)),$(MODEL_OPTIONS))
$(MODEL_CONFIG): force-model-config
endif

$(MODEL_CONFIG):
	@mkdir -p $(@D)
	@rm -rf "$(VTOP_DIR)"
	@printf '%s\n' '$(MODEL_OPTIONS)' > $@

# 分组目标共享一次 Verilator 生成和归档操作。
$(VTOP_HEADERS) $(VTOP_ARCHIVES) &: $(SHARED_RTL_FILES) $(MODEL_RTL) $(MODEL_MAKEFILES) $(MODEL_CONFIG)
	@mkdir -p $(VTOP_DIR)
	@$(VERILATOR) $(VTOP_FLAGS) --top-module $(MODEL_TOP) $(RTL_SOURCES) $(MODEL_RTL)
	@$(MAKE) -s -C $(VTOP_DIR) -f Vtop.mk $(notdir $(VTOP_ARCHIVES))

$(MODEL_DIR)/obj/%.o: %.c $(MODEL_MAKEFILES) $(MODEL_CONFIG)
	@mkdir -p $(@D)
	@$(CC) $(CPPFLAGS) $(MODEL_CPPFLAGS) $(CFLAGS) -std=gnu11 $(MODEL_WARNINGS) -c $< -o $@

$(MODEL_DIR)/obj/src/verilator/dpi_memory.o: MODEL_CPPFLAGS += $(VTOP_CPPFLAGS)
$(MODEL_DIR)/obj/src/verilator/dpi_memory.o: $(VTOP_DIR)/Vtop__Dpi.h

$(MODEL_DIR)/obj/%.o: %.cpp $(VTOP_HEADERS) $(MODEL_MAKEFILES)
	@mkdir -p $(@D)
	@$(CXX) $(CPPFLAGS) $(MODEL_CPPFLAGS) $(VTOP_CPPFLAGS) $(CXXFLAGS) $(MODEL_CXXFLAGS) -c $< -o $@

# 链接模型对象、Verilator 静态库与平台依赖，由符号表限制公开接口。
$(MODEL_SO): $(MODEL_OBJECTS) $(VTOP_ARCHIVES) $(PLATFORM_LIBS) $(MODEL_EXPORTS) $(MODEL_MAKEFILES)
	@$(CXX) $(LDFLAGS) $(MODEL_LDFLAGS) -o $@.tmp $(MODEL_OBJECTS) $(VTOP_ARCHIVES) $(PLATFORM_LIBS) $(MODEL_LDLIBS) $(LDLIBS)
	@mv -f $@.tmp $@

.PHONY: build force-model-config

-include $(MODEL_OBJECTS:.o=.d)
