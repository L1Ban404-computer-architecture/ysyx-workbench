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

uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};

uint8_t *init_mem(char *img_file) {
  memset(pmem, rand(), CONFIG_MSIZE);
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT,
      PMEM_RIGHT);
  if (img_file) {
    FILE *fp = fopen(img_file, "rb");
    Assert(fp, "Can not open '%s'", img_file);
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    Log("The image is %s, size = %ld", img_file, size);
    fseek(fp, 0, SEEK_SET);
    int ret = fread(pmem, size, 1, fp);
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
    memcpy(pmem, img, sizeof(img));
  }
  return pmem;
}

word_t paddr_read(paddr_t addr, int len) {
  Assert(addr >= CONFIG_MBASE && addr + 4 - 1 < CONFIG_MBASE + CONFIG_MSIZE,
         "physical address is out of bound" FMT_PADDR, addr);
  return *(word_t *)(pmem + (addr & ~3) - CONFIG_MBASE);
}

void paddr_write(paddr_t addr, word_t data, uint8_t mask) {
  Assert(addr >= CONFIG_MBASE && addr + 4 - 1 < CONFIG_MBASE + CONFIG_MSIZE,
         "physical address is out of bound" FMT_PADDR, addr);
  word_t old_data = *(word_t *)(pmem + (addr & ~3) - CONFIG_MBASE);
  word_t mask_ext = 0;
  for (int i = 0; i < 4; i++) {
    bool bytemask = (mask & (1 << i)) != 0;
    mask_ext = (mask_ext >> 8) | (bytemask ? 0xFF000000 : 0x00000000);
  }
  word_t new_data = (old_data & (~mask_ext)) | (data & mask_ext);
  *(word_t *)(pmem + (addr & ~3) - CONFIG_MBASE) = new_data;
}