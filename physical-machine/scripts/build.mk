.DEFAULT_GOAL = app

# Add necessary options if the target is a shared library
ifeq ($(SHARE),1)
SO = -so
CFLAGS  += -fPIC -fvisibility=hidden
LDFLAGS += -shared -fPIC
endif

WORK_DIR  = $(shell pwd)
BUILD_DIR = $(WORK_DIR)/build

INC_PATH := $(WORK_DIR)/include $(NEMU_HOME)/include $(INC_PATH)
OBJ_DIR  = $(BUILD_DIR)/obj-$(NAME)$(SO)
BINARY   = $(BUILD_DIR)/$(NAME)$(SO)

ifeq ($(CORE),NPC)
CFLAGS += -DCONFIG_CORE_NPC
CFLAGS += -Wno-sign-compare
RTLARCHIVES = $(NPC_HOME)/build/verilator/libVtop.a $(NPC_HOME)/build/verilator/libverilated.a
ARCHIVES += $(RTLARCHIVES)
LIBS += -lz
$(NPC_HOME)/build/verilator/libverilated.a: $(NPC_HOME)/build/verilator/libVtop.a
$(NPC_HOME)/build/verilator/libVtop.a:
	@echo "Building NPC RTL libraries..."
	@$(MAKE) -C $(NPC_HOME) -e verilate
endif

# Compilation flags
ifeq ($(CC),clang)
CXX := clang++
else
CXX := g++
endif
LD := $(CXX)
INCLUDES = $(addprefix -I, $(INC_PATH))
CFLAGS  += -O2 -MMD -Wall 
LDFLAGS += -O2

OBJS = $(patsubst $(PM_HOME)/%.c,$(OBJ_DIR)/%.o,$(filter %.c,$(SRCS))) \
       $(patsubst $(PM_HOME)/%.cpp,$(OBJ_DIR)/%.o,$(filter %.cpp,$(SRCS))) \
       $(patsubst $(PM_HOME)/%.cc,$(OBJ_DIR)/%.o,$(CXXSRC))

# Compilation patterns
$(OBJ_DIR)/%.o: $(PM_HOME)/%.c
	@echo + CC $<
	@mkdir -p $(dir $@)
	@$(CC) $(EXTRA_CFLAGS_$<) $(CFLAGS) $(INCLUDES) -c -o $@ $<
	$(call call_fixdep, $(@:.o=.d), $@)

$(OBJ_DIR)/%.o: $(PM_HOME)/%.cpp
	@echo + CXX $<
	@mkdir -p $(dir $@)
	@$(CXX) $(CFLAGS) $(CXXFLAGS) -c -o $@ $<
	$(call call_fixdep, $(@:.o=.d), $@)

$(OBJ_DIR)/%.o: $(PM_HOME)/%.cc
	@echo + CXX $<
	@mkdir -p $(dir $@)
	@$(CXX) $(CFLAGS) $(CXXFLAGS) -c -o $@ $<
	$(call call_fixdep, $(@:.o=.d), $@)

# Depencies
-include $(OBJS:.o=.d)

# Some convenient rules

app: $(BINARY)

$(BINARY):: $(ARCHIVES) $(OBJS)
	@echo + LD $@
	@$(LD) -o $@ $(OBJS) $(LDFLAGS) $(ARCHIVES) $(LIBS)

clean:
	-rm -rf $(BUILD_DIR)

.PHONY: app clean $(RTLARCHIVES)
