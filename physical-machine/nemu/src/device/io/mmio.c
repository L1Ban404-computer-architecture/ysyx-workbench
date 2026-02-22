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
#include "common/debug.h"
#include <assert.h>
#include <debugger.h>
#include <device/map.h>
#include <isa.h>
#include <memory/paddr.h>
#include <stdbool.h>

#define NR_MAP 16

extern DebugInfo debug_info;
static IOMap maps[NR_MAP] = {};
static int nr_map = 0;

IOMap *fetch_mmio_map(paddr_t addr) {
  Assert(addr != 0, "Address cannot be zero");
  IOMap *map = NULL;
  for (int i = 0; i < NR_MAP; i++) {
    if (map_inside(maps + i, addr)) {
      map = maps + i;
      break;
    }
  }
  return map;
}

static void report_mmio_overlap(const char *name1, paddr_t l1, paddr_t r1,
                                const char *name2, paddr_t l2, paddr_t r2) {
  panic("MMIO region %s@[" FMT_PADDR ", " FMT_PADDR "] is overlapped "
        "with %s@[" FMT_PADDR ", " FMT_PADDR "]",
        name1, l1, r1, name2, l2, r2);
}

/* device interface */
IOMap *add_mmio_map(const char *name, paddr_t addr, void *space, uint32_t len,
                    io_callback_t callback, bool in_mem) {
  assert(nr_map < NR_MAP);
  paddr_t left = addr, right = addr + len - 1;
  // if (in_pmem(left) || in_pmem(right)) {
  //   report_mmio_overlap(name, left, right, "pmem", PMEM_LEFT, PMEM_RIGHT);
  // }
  for (int i = 0; i < nr_map; i++) {
    if (likely(left > maps[i].high || right < maps[i].low))
      continue;
    report_mmio_overlap(name, left, right, maps[i].name, maps[i].low,
                        maps[i].high);
  }

  maps[nr_map] = (IOMap){.name = name,
                         .low = addr,
                         .high = addr + len - 1,
                         .space = space,
                         .callback = callback,
                         .in_mem = in_mem};
  Log("Add mmio map '%s' at [" FMT_PADDR ", " FMT_PADDR "]", maps[nr_map].name,
      maps[nr_map].low, maps[nr_map].high);
  nr_map++;
  return &maps[nr_map - 1];
}

// flash和sram的读写会在paddr.c提前截断
word_t mmio_read(paddr_t addr, int len) {
  IOMap *map = fetch_mmio_map(addr);
  Assert(map != NULL, "cannot find mmio map for addr " FMT_PADDR, addr);
  word_t ret = map_read(addr, len, map);
#ifdef CONFIG_DTRACE
  debug_info.paddrr_flag = true;
  debug_info.paddr = addr;
  debug_info.len = len;
  debug_info.in_mem_flag = map->in_mem;
  debug_info.data = ret;
  debug_info.dev_name = map->name;
#endif
  IFDEF(CONFIG_DIFFTEST, difftest_skip_ref());
  return ret;
}

void mmio_write(paddr_t addr, int len, word_t data) {
  IOMap *map = fetch_mmio_map(addr);
  Assert(map != NULL, "cannot find mmio map for addr " FMT_PADDR, addr);
#ifdef CONFIG_DTRACE
  debug_info.paddrw_flag = true;
  debug_info.paddrr_flag = false;
  debug_info.paddr = addr;
  debug_info.len = len;
  debug_info.in_mem_flag = map->in_mem;
  debug_info.data = data;
  debug_info.dev_name = map->name;
#endif
  map_write(addr, len, data, map);
  IFDEF(CONFIG_DIFFTEST, difftest_skip_ref());
}
