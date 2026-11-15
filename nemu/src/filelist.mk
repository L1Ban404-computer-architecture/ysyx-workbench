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

SRCS-y += src/utils/logger.cpp

SRCS-y += src/memory/backing.cpp
SRCS-y += src/memory/address_space.cpp
SRCS-y += src/memory/storage.cpp

SRCS-y += src/device/clint.cpp
SRCS-y += src/device/uart16550.cpp
SRCS-y += src/device/spi.cpp
SRCS-y += src/device/gpio.cpp
SRCS-y += src/device/ps2.cpp
SRCS-y += src/device/vga.cpp
SRCS-y += src/device/device_manager.cpp

SRCS-y += src/isa/riscv32/csr.cpp
SRCS-y += src/isa/riscv32/executor.cpp

SRCS-y += src/core/model.cpp
SRCS-y += src/api/runner_api.cpp

INC_PATH += $(RUNNER_API_DIR)
INC_PATH += $(RUNNER_CONTRACT_DIR)

SHARE = 1
