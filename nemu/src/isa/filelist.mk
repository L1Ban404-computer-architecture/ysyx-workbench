#***************************************************************************************
# Copyright (c) 2014-2024 Zihao Yu, Nanjing University
#
# NEMU is licensed under Mulan PSL v2.
# You can use this software according to the terms and conditions of the Mulan PSL v2.
# You may obtain a copy of Mulan PSL v2 at:
#          http://license.coscl.org.cn/MulanPSL2
#
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
# EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
# MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
#
# See the Mulan PSL v2 for more details.
#**************************************************************************************/

INC_PATH += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/include
DIRS-y += src/isa/$(GUEST_ISA)

ifdef CONFIG_CORE_NPC
INC_PATH += $(NPC_HOME)/build/verilator $(VERILATOR_HOME)/include $(VERILATOR_HOME)/include/vltstd
SRCS-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/core_npc.cpp
SRCS-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/init_npc.cpp
SRCS-BLACKLIST-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/core_nemu.c
SRCS-BLACKLIST-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/init_nemu.c
else
SRCS-BLACKLIST-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/core_npc.cpp
SRCS-BLACKLIST-y += $(NEMU_HOME)/src/isa/$(GUEST_ISA)/init_npc.cpp
endif