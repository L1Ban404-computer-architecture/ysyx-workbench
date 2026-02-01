/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/
#include "common/debug.h"
#include <debugger.h>
#include <device/map.h>
#include <device/mmio.h>
#include <isa.h>
#include <memory/host.h>
#include <memory/paddr.h>
#include <platform.h>

extern DebugInfo debug_info;
extern IOMap *flash_map;
extern IOMap *sram_map;
extern IOMap *sdram_map;

uint8_t *guest_to_host(paddr_t paddr) {
  IOMap *map = fetch_mmio_map(paddr);
  Assert(map, "PADDR_TO_HOST failed! addr = " FMT_PADDR, paddr);
  return map_addr_to_host(map, paddr);
}

// 只能从flash中取指令
word_t paddr_ifetch(paddr_t addr, int len) {
  Assert(map_inside(flash_map, addr),
         "PADDR_IFETCH out of bound: addr = " FMT_PADDR, addr);
  return host_read(map_addr_to_host(flash_map, addr), len);
}

word_t paddr_read(paddr_t addr, int len) {
  if (map_inside(sram_map, addr)) {
    word_t ret = host_read(map_addr_to_host(sram_map, addr), len);
#ifdef CONFIG_MTRACE
    debug_info.paddrr_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = ret;
    debug_info.dev_name = "sram";
#endif
    IFDEF(CONFIG_DIFFTEST, difftest_skip_ref());
    return ret;
  }
  if (map_inside(sdram_map, addr)) {
    word_t ret = host_read(map_addr_to_host(sdram_map, addr), len);
#ifdef CONFIG_MTRACE
    debug_info.paddrr_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = ret;
    debug_info.dev_name = "sdram";
#endif
    return ret;
  }
  if (map_inside(flash_map, addr)) {
    word_t ret = host_read(map_addr_to_host(flash_map, addr), len);
#ifdef CONFIG_MTRACE
    debug_info.paddrr_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = ret;
    debug_info.dev_name = "flash";
#endif
    return ret;
  }
  IFDEF(CONFIG_DEVICE, return mmio_read(addr, len));
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (likely(map_inside(sram_map, addr))) {
#ifdef CONFIG_MTRACE
    debug_info.paddrw_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = data;
    debug_info.dev_name = "sram";
#endif
    host_write(map_addr_to_host(sram_map, addr), len, data);
    IFDEF(CONFIG_DIFFTEST, difftest_skip_ref());
    return;
  }
  if (likely(map_inside(sdram_map, addr))) {
#ifdef CONFIG_MTRACE
    debug_info.paddrw_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = data;
    debug_info.dev_name = "sdram";
#endif
    host_write(map_addr_to_host(sdram_map, addr), len, data);
    return;
  }
  IFDEF(CONFIG_DEVICE, mmio_write(addr, len, data); return);
  return;
}

uint8_t *init_mem(char *img_file) {
  memset(flash_map->space, rand(), CONFIG_FLASH_SIZE);
  if (img_file) {
    FILE *fp = fopen(img_file, "rb");
    Assert(fp, "Can not open '%s'", img_file);
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    Log("The image is %s, size = %ld", img_file, size);
    Assert(size <= CONFIG_FLASH_SIZE,
           "Image size (%ld) exceeds FLASH size (%d)", size, CONFIG_FLASH_SIZE);
    fseek(fp, 0, SEEK_SET);
    int ret = fread(flash_map->space, size, 1, fp);
    assert(ret == 1);
    fclose(fp);
  } else {
    uint32_t img[] = {
        0x00000297, // auipc t0,0
        0x00028823, // sb  zero,16(t0)
        0x0102c503, // lbu a0,16(t0)
        0x00100073, // ebreak (used as nemu_trap)
        0xdeadbeef, // some data
    };
    memcpy(flash_map->space, img, sizeof(img));
  }
  return flash_map->space;
}

// #if defined(CONFIG_PMEM_MALLOC)
// static uint8_t *pmem = NULL;
// #else // CONFIG_PMEM_GARRAY
// static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
// #endif
// static void out_of_bound(paddr_t addr) {
//   extern CPU_state cpu;
//   engine_state.state = ENGINE_ABORT;
//   engine_state.halt_pc = cpu.pc;
//   error_log("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR
//             ", " FMT_PADDR "] at pc = " FMT_WORD,
//             addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
// }
