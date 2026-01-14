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

#include <debugger.h>
#include <device/mmio.h>
#include <isa.h>
#include <memory/host.h>
#include <memory/paddr.h>
#include <platform.h>
#include <stdbool.h>

extern DebugInfo debug_info;

#if defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else // CONFIG_PMEM_GARRAY
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

uint8_t *guest_to_host(paddr_t paddr) { return pmem + paddr - CONFIG_MBASE; }
paddr_t host_to_guest(uint8_t *haddr) { return haddr - pmem + CONFIG_MBASE; }

uint8_t *init_mem(char *img_file) {
#if defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT,
      PMEM_RIGHT);
  if (img_file) {
    FILE *fp = fopen(img_file, "rb");
    Assert(fp, "Can not open '%s'", img_file);
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    Log("The image is %s, size = %ld", img_file, size);
    fseek(fp, 0, SEEK_SET);
    int ret = fread(guest_to_host(RESET_VECTOR), size, 1, fp);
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
    memcpy(guest_to_host(RESET_VECTOR), img, sizeof(img));
  }
  return pmem;
}

static void out_of_bound(paddr_t addr) {
  extern CPU_state cpu;
  engine_state.state = ENGINE_ABORT;
  engine_state.halt_pc = cpu.pc;
  error_log("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR
            ", " FMT_PADDR "] at pc = " FMT_WORD,
            addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
}

word_t paddr_ifetch(paddr_t addr, int len) {
  if (likely(in_pmem(addr))) {
    return host_read(guest_to_host(addr), len);
  }
  out_of_bound(addr);
  return 0;
}

word_t paddr_read(paddr_t addr, int len) {
#ifndef CONFIG_DEVICE
  if (addr == 0x20000000 || addr == 0x20000004) {
    Assert(len == 4, "Only support reading one word to TIMER");
    word_t ret = get_time() >> (addr == 0x20000000 ? 0 : 32);
#ifdef CONFIG_DIFFTEST
    difftest_skip_ref();
#endif
#ifdef CONFIG_MTRACE
    extern bool updateflag;
    if (updateflag) {
      debug_info.paddrr_flag = true;
      debug_info.paddr = addr;
      debug_info.len = len;
      debug_info.in_mem_flag = false;
      debug_info.data = ret;
      debug_info.dev_name = "TIMER";
    }
#endif
    return ret;
  }
#endif

  if (likely(in_pmem(addr))) {
    word_t ret = host_read(guest_to_host(addr), len);
#ifdef CONFIG_MTRACE
    extern bool updateflag;
    if (updateflag) {
      debug_info.paddrr_flag = true;
      debug_info.paddr = addr;
      debug_info.len = len;
      debug_info.in_mem_flag = true;
      debug_info.data = ret;
    }
#endif
    return ret;
  }

  IFDEF(CONFIG_DEVICE, return mmio_read(addr, len));
  out_of_bound(addr);
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  printf("paddr_write addr: 0x%08x, len: %d, data: 0x%08x\n", addr, len, data);
  exit(0);

#ifndef CONFIG_DEVICE
  if (addr == 0x10000000) {
    Assert(len == 1, "Only support writing one byte to UART");
#ifdef CONFIG_DIFFTEST
    difftest_skip_ref();
#endif
    putchar(data);
#ifdef CONFIG_MTRACE
    debug_info.paddrw_flag = true;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = false;
    debug_info.data = data;
    debug_info.dev_name = "UART";
#endif
    return;
  }
#endif

  if (likely(in_pmem(addr))) {
    host_write(guest_to_host(addr), len, data);
#ifdef CONFIG_MTRACE
    debug_info.paddrw_flag = true;
    debug_info.paddrr_flag = false;
    debug_info.paddr = addr;
    debug_info.len = len;
    debug_info.in_mem_flag = true;
    debug_info.data = data;
#endif
    return;
  }
  if (len == 0b0001)
    len = 1;
  else if (len == 0b0011)
    len = 2;
  else if (len == 0b1111)
    len = 4;
  IFDEF(CONFIG_DEVICE, return mmio_write(addr, len, data));
  out_of_bound(addr);
}
