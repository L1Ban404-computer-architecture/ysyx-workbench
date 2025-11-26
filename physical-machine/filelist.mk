# 简洁起见，平台无关部分的filelist全写在这里
# 事实上，我完全不理解为什么filelist要分散在不同角落，在重构时引起了很多bug，感觉不如在一个文件中分段写清楚

INC_PATH += $(PM_HOME)/include

# difftest
INC_PATH += $(PM_HOME)/debugger/difftest/include
DIRS-$(CONFIG_DIFFTEST) += $(PM_HOME)/debugger/difftest/isa/$(GUEST_ISA)
SRCS-$(CONFIG_DIFFTEST) += $(PM_HOME)/debugger/difftest/dut.c

# sdb
DIRS-$(CONFIG_SDB) += $(PM_HOME)/debugger/sdb

# trace
DIRS-$(CONFIG_TRACE) += $(PM_HOME)/debugger/trace

# isa
INC_PATH += $(PM_HOME)/isa/$(GUEST_ISA)/include
DIRS-y += $(PM_HOME)/isa/$(GUEST_ISA)

# utils
DIRS-y += $(PM_HOME)/utils 
ifeq ($(CONFIG_ITRACE)$(CONFIG_IQUEUE)$(CONFIG_SDB),)
SRCS-BLACKLIST-y += $(PM_HOME)/utils/disasm.c
else
LIBCAPSTONE = $(PM_HOME)/tools/capstone/repo/libcapstone.so.5
EXTRA_CFLAGS_$(PM_HOME)/utils/disasm.c = -I$(PM_HOME)/tools/capstone/repo/include -DPM_HOME=\"$(PM_HOME)\"
$(PM_HOME)/utils/disasm.c: $(LIBCAPSTONE)
$(LIBCAPSTONE):
	$(MAKE) -C $(PM_HOME)/tools/capstone
endif

# engine
INC_PATH += $(PM_HOME)/engine/$(ENGINE)
DIRS-y += $(PM_HOME)/engine/$(ENGINE)
