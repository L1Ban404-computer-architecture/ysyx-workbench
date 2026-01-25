/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#ifndef __MEMORY_PADDR_H__
#define __MEMORY_PADDR_H__

#include "common/debug.h"
#include "debugger.h"
#include <common.h>

#define PMEM_LEFT ((paddr_t)CONFIG_MBASE)
#define PMEM_RIGHT ((paddr_t)CONFIG_MBASE + CONFIG_MSIZE - 1)
#define RESET_VECTOR (PMEM_LEFT + CONFIG_PC_RESET_OFFSET)

// 地址映射表结构
typedef struct AddressRange {
  uint32_t start;
  uint32_t end;
  const char *name;
  bool is_memory;
} AddressRange;

// 设备索引枚举
typedef enum {
  ADDR_CLINT,
  ADDR_SRAM,
  ADDR_UART,
  ADDR_SPI,
  ADDR_MROM,
  ADDR_VGA,
  ADDR_FLASH,
  ADDR_CHIPLINK_MMIO,
  ADDR_PSRAM,
  ADDR_SDRAM,
  ADDR_CHIPLINK_MEM,
  ADDR_MAP_NUM
} AddrMapIndex;

// 各模块大小定义（用于数组声明）
#define MROM_SIZE (0x20000fff - 0x20000000 + 1)
#define FLASH_SIZE (0x3fffffff - 0x30000000 + 1)
#define SRAM_SIZE (0x0fffffff - 0x0f000000 + 1)

// 设备列表（用于遍历）
static const AddressRange addr_map[ADDR_MAP_NUM] = {
    {0x02000000, 0x0200ffff, "CLINT", false},
    {0x0f000000, 0x0fffffff, "SRAM", true},
    {0x10000000, 0x10000fff, "UART", false},
    {0x10001000, 0x10001fff, "SPI", false},
    {0x20000000, 0x20000fff, "MROM", true},
    {0x21000000, 0x211fffff, "VGA", false},
    {0x30000000, 0x3fffffff, "Flash", false},
    {0x40000000, 0x7fffffff, "ChipLink MMIO", false},
    {0x80000000, 0x9fffffff, "PSRAM", true},
    {0xa0000000, 0xbfffffff, "SDRAM", true},
    {0xc0000000, 0xffffffff, "ChipLink MEM", true}};

extern uint8_t mrom[MROM_SIZE] PG_ALIGN;
extern uint8_t flash[FLASH_SIZE] PG_ALIGN;

#ifdef __cplusplus
extern "C" {
#endif

static inline uint8_t *guest_to_mrom(paddr_t paddr) {
  if (paddr >= addr_map[ADDR_MROM].start && paddr <= addr_map[ADDR_MROM].end) {
    return &mrom[paddr - addr_map[ADDR_MROM].start];
  } else {
    Assert(0, "paddr out of mrom range: " FMT_PADDR, paddr);
  }
}
static inline uint8_t *guest_to_flash(paddr_t paddr) {
  if (paddr >= addr_map[ADDR_FLASH].start &&
      paddr <= addr_map[ADDR_FLASH].end) {
    return &flash[paddr - addr_map[ADDR_FLASH].start];
  } else {
    Assert(0, "paddr out of flash range: " FMT_PADDR, paddr);
  }
}

static inline uint32_t mem_read(paddr_t paddr) {
  if (paddr >= addr_map[ADDR_MROM].start && paddr <= addr_map[ADDR_MROM].end) {
    return *(uint32_t *)guest_to_mrom(paddr);
  } else if (paddr >= addr_map[ADDR_FLASH].start &&
             paddr <= addr_map[ADDR_FLASH].end) {
    return *(uint32_t *)guest_to_flash(paddr);
  } else if (paddr >= addr_map[ADDR_SRAM].start &&
             paddr <= addr_map[ADDR_SRAM].end) {
/////////////tmp solution for sram read/////////////
#ifdef CONFIG_DIFFTEST
    difftest_skip_ref();
#endif
    Assert(0, "paddr in sram range: " FMT_PADDR, paddr);
  } else {
    Assert(0, "paddr out of memory range: " FMT_PADDR, paddr);
  }
}

#ifdef __cplusplus
}
#endif

#endif
