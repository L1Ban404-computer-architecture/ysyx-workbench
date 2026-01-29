/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NPC is licensed under Mulan PSL v2.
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
#include <memory.h>

uint8_t mrom[MROM_SIZE] PG_ALIGN = {};
uint8_t flash[FLASH_SIZE] PG_ALIGN = {};

uint8_t *init_mem(char *img_file) {
  memset(flash, rand(), FLASH_SIZE);
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT,
      PMEM_RIGHT);
  if (img_file) {
    FILE *fp = fopen(img_file, "rb");
    Assert(fp, "Can not open '%s'", img_file);
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    Log("The image is %s, size = %ld", img_file, size);
    fseek(fp, 0, SEEK_SET);
    int ret = fread(guest_to_flash(RESET_VECTOR), size, 1, fp);
    assert(ret == 1);
    fclose(fp);
  } else {
    uint32_t img[] = {
        0x00000297, // auipc t0,0
        0x00028823, // sb  zero,16(t0)
        0x0102c503, // lbu a0,16(t0)
        0x00100073, // ebreak (used as npc_trap)
        0xdeadbeef, // some data
    };
    memcpy(guest_to_flash(RESET_VECTOR), img, sizeof(img));
  }
  return flash;
}

word_t paddr_read(paddr_t addr, int len) {
  Assert(addr >= CONFIG_MBASE && addr + len - 1 < CONFIG_MBASE + CONFIG_MSIZE,
         "physical address is out of bound: " FMT_PADDR, addr);
  word_t mask = (1ULL << (len * 8)) - 1;
  return *(word_t *)(flash + addr - CONFIG_MBASE) & mask;
}