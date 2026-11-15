/*
 * 快速、破坏性的内存自检程序
 *
 * 测试范围由 TEST_START 和 TEST_END 定义，采用左闭右开的字节区间
 * [TEST_START, TEST_END)。调用者可以通过编译选项覆盖这两个宏；未覆盖时，
 * 程序默认测试 Abstract Machine 提供的完整堆区。runner 平台把程序映像放在
 * SDRAM 的堆区之前，因此默认配置不会覆盖正在执行的代码、只读数据、全局数据
 * 或 BSS。
 *
 * 本程序不会逐字扫描整个测试范围。对于当前约 128 MiB 的 SDRAM，完整扫描
 * 会产生大量低价值的重复访问，既慢，也不能比定向测试更准确地定位地址译码、
 * 数据线或写使能故障。程序改用以下互补的测试阶段：
 *
 *   1. 数据总线测试：检查每一位能否独立写入 0 和 1；
 *   2. 地址总线测试：检查二次幂偏移地址之间是否发生混叠；
 *   3. 全范围分层抽样：保证测试范围的各个 256 KiB 分段均被访问；
 *   4. 连续 March 测试：在小窗口中检查相邻单元干扰和访问方向相关故障；
 *   5. 混合粒度测试：检查 byte/halfword 写使能和小端数据排列。
 *
 * 所有真实访存均通过 volatile 指针完成，防止编译器删除、合并访存，或者用
 * 寄存器中的旧值代替硬件读取。任一阶段发现首个错误后立即停止，以保留最直接
 * 的故障现场和诊断信息。
 */
#include "trap.h"
#include <stdint.h>

#ifndef TEST_START
#define TEST_START ((uintptr_t)heap.start)
#endif

#ifndef TEST_END
#define TEST_END ((uintptr_t)heap.end)
#endif

#define WORD_SIZE              ((uintptr_t)sizeof(uint32_t))
#define SAMPLE_SEGMENT_SIZE    ((uintptr_t)0x00040000u) /* 256 KiB */
#define CONTIGUOUS_TEST_SIZE   ((uintptr_t)0x00010000u) /* 64 KiB */
#define MIXED_WIDTH_TEST_SIZE  ((uintptr_t)0x00001000u) /* 4 KiB */
#define SAMPLES_PER_SEGMENT    3u

static int fail(const char *test, uint32_t width, uintptr_t addr,
                uint32_t expected, uint32_t actual) {
  printf("[memtest] %s FAIL: width=%u addr=0x%08x "
         "expected=0x%08x actual=0x%08x\n",
         test, width, (uint32_t)addr, expected, actual);
  return 1;
}

static int range_fail(uintptr_t raw_start, uintptr_t raw_end) {
  printf("[memtest] invalid range: start=0x%08x end=0x%08x\n",
         (uint32_t)raw_start, (uint32_t)raw_end);
  return 1;
}

/*
 * 将地址的高、低位充分混合为 32 位数据图样。
 *
 * 图样只由地址决定，因此写阶段和读阶段可以独立计算同一个期望值，无需在
 * SRAM 栈中保存镜像或采样地址表。乘法常量均为奇数，配合异或移位可以让相邻
 * 地址得到差异较大的结果，降低重复数据掩盖地址混叠或相邻单元干扰的概率。
 */
static uint32_t address_pattern(uintptr_t addr) {
  uint32_t value = (uint32_t)addr;
  value ^= value >> 16;
  value *= 0x7feb352du;
  value ^= value >> 15;
  value *= 0x846ca68bu;
  value ^= value >> 16;
  return value ^ 0x5a5aa5a5u;
}

static uint32_t sampled_pattern(uintptr_t addr, int inverted) {
  uint32_t value = address_pattern(addr);
  return inverted ? ~value : value;
}

static uint8_t byte_pattern(uintptr_t addr, uint32_t lane) {
  uint32_t value = address_pattern(addr);
  return (uint8_t)((value >> (lane * 5)) ^
                   (0x39u + lane * 0x31u));
}

static uint16_t half_pattern(uintptr_t addr, uint32_t half) {
  uint32_t value = address_pattern(addr);
  return (uint16_t)((value >> (half * 11)) ^
                    (0x81f0u + half * 0x246du));
}

static uint32_t replace_byte(uint32_t word, uint32_t lane, uint8_t value) {
  uint32_t shift = lane * 8;
  return (word & ~(0xffu << shift)) | ((uint32_t)value << shift);
}

static uint32_t replace_half(uint32_t word, uint32_t half, uint16_t value) {
  uint32_t shift = half * 16;
  return (word & ~(0xffffu << shift)) | ((uint32_t)value << shift);
}

static uint32_t mixed_expected(uintptr_t addr, uint32_t byte_lanes,
                               uint32_t halves) {
  uint32_t expected = address_pattern(addr);

  /*
   * 期望值严格按照实际写入顺序重建：先覆盖 byte lane，再覆盖 halfword。
   * halfword 阶段发生得更晚，因此它应当覆盖对应的两个 byte lane。
   */
  for (uint32_t lane = 0; lane < byte_lanes; lane++) {
    expected = replace_byte(expected, lane, byte_pattern(addr, lane));
  }
  for (uint32_t half = 0; half < halves; half++) {
    expected = replace_half(expected, half, half_pattern(addr, half));
  }
  return expected;
}

/*
 * 数据总线测试
 *
 * walking-1 让每一根数据线单独为 1，walking-0 让每一根数据线单独为 0，
 * 用于发现数据线固定电平、开路或相互短接。随后补充常见的交错图样，以覆盖
 * 相邻数据位同时翻转时才出现的问题。
 *
 * 这里有意采用写后立即读取：本阶段只隔离数据通路问题。需要延迟读取和检测
 * 存储单元相互干扰的场景，由后续全范围抽样及连续 March 测试负责。
 */
static int test_data_bus(uintptr_t addr) {
  static const uint32_t fixed_patterns[] = {
    0x00000000u, 0xffffffffu, 0xaaaaaaaau, 0x55555555u,
    0xccccccccu, 0x33333333u, 0xf0f0f0f0u, 0x0f0f0f0fu,
  };

  printf("[memtest] data bus test start\n");

  for (uint32_t bit = 0; bit < 32; bit++) {
    uint32_t expected = 1u << bit;
    *(volatile uint32_t *)addr = expected;
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != expected) {
      return fail("data-walking-1", 32, addr, expected, actual);
    }
  }

  for (uint32_t bit = 0; bit < 32; bit++) {
    uint32_t expected = ~(1u << bit);
    *(volatile uint32_t *)addr = expected;
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != expected) {
      return fail("data-walking-0", 32, addr, expected, actual);
    }
  }

  for (uint32_t i = 0; i < LENGTH(fixed_patterns); i++) {
    uint32_t expected = fixed_patterns[i];
    *(volatile uint32_t *)addr = expected;
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != expected) {
      return fail("data-fixed-pattern", 32, addr, expected, actual);
    }
  }

  printf("[memtest] data bus test PASS\n");
  return 0;
}

/*
 * 地址总线及混叠测试
 *
 * 测试点使用相对于 start 的二次幂字偏移，使每一轮主要改变一根地址线。
 * 算法分为两部分：
 *
 *   1. 所有偏移点写入 pattern，基准点写入 antipattern；若某个偏移点随之
 *      改变，说明该地址与基准点发生混叠；
 *   2. 每次只把一个偏移点改成 antipattern，然后检查基准点和其他全部偏移
 *      点仍为 pattern；这样可以发现两根被测地址线之间的短接或镜像。
 *
 * 各点先成组写入、再统一读取，不能改成逐点写后立即读，否则两个逻辑地址映射
 * 到同一物理单元时，后一次写入覆盖前一次写入的现象可能无法被观察到。
 */
static int test_address_bus(uintptr_t start, uintptr_t end) {
  const uint32_t pattern = 0xaaaaaaaau;
  const uint32_t antipattern = 0x55555555u;
  const uintptr_t word_count = (end - start) / WORD_SIZE;

  printf("[memtest] address bus test start\n");

  for (uintptr_t offset = 1; offset < word_count; offset <<= 1) {
    *(volatile uint32_t *)(start + offset * WORD_SIZE) = pattern;
    if (offset > UINTPTR_MAX / 2) {
      break;
    }
  }

  *(volatile uint32_t *)start = antipattern;
  for (uintptr_t offset = 1; offset < word_count; offset <<= 1) {
    uintptr_t addr = start + offset * WORD_SIZE;
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != pattern) {
      return fail("address-base-alias", 32, addr, pattern, actual);
    }
    if (offset > UINTPTR_MAX / 2) {
      break;
    }
  }

  *(volatile uint32_t *)start = pattern;
  for (uintptr_t test_offset = 1;
       test_offset < word_count;
       test_offset <<= 1) {
    uintptr_t test_addr = start + test_offset * WORD_SIZE;
    *(volatile uint32_t *)test_addr = antipattern;

    uint32_t base_actual = *(volatile uint32_t *)start;
    if (base_actual != pattern) {
      return fail("address-offset-alias", 32, start,
                  pattern, base_actual);
    }

    for (uintptr_t offset = 1; offset < word_count; offset <<= 1) {
      if (offset != test_offset) {
        uintptr_t addr = start + offset * WORD_SIZE;
        uint32_t actual = *(volatile uint32_t *)addr;
        if (actual != pattern) {
          return fail("address-line-short", 32, addr, pattern, actual);
        }
      }
      if (offset > UINTPTR_MAX / 2) {
        break;
      }
    }

    *(volatile uint32_t *)test_addr = pattern;
    if (test_offset > UINTPTR_MAX / 2) {
      break;
    }
  }

  printf("[memtest] address bus test PASS\n");
  return 0;
}

/*
 * 返回一个 256 KiB 分段中的确定性采样地址。
 *
 * 每段选择首字、末字和一个由分段编号混合产生的内部字。首末采样覆盖分段
 * 边界，内部采样避免测试地址始终具有相同的低位。最后一个分段很小时三个地址
 * 可能重复；由于期望图样只由地址决定，重复写入不会改变测试语义。
 */
static uintptr_t segment_sample(uintptr_t segment_start,
                                uintptr_t segment_end,
                                uintptr_t segment_index,
                                uint32_t sample) {
  uintptr_t word_count = (segment_end - segment_start) / WORD_SIZE;

  if (sample == 0) {
    return segment_start;
  }
  if (sample == 1) {
    return segment_end - WORD_SIZE;
  }

  uint32_t mixed = (uint32_t)segment_index * 0x9e3779b9u + 0x7f4a7c15u;
  mixed ^= mixed >> 16;
  mixed *= 0x85ebca6bu;
  mixed ^= mixed >> 13;
  return segment_start + ((uintptr_t)mixed % word_count) * WORD_SIZE;
}

/* 计算指定分段经过测试范围裁剪后的实际首尾地址。 */
static void segment_bounds(uintptr_t start, uintptr_t end,
                           uintptr_t segment,
                           uintptr_t *segment_start,
                           uintptr_t *segment_end) {
  *segment_start = start + segment * SAMPLE_SEGMENT_SIZE;
  uintptr_t remaining = end - *segment_start;
  uintptr_t segment_size =
    remaining < SAMPLE_SEGMENT_SIZE ? remaining : SAMPLE_SEGMENT_SIZE;
  *segment_end = *segment_start + segment_size;
}

/*
 * 全范围分层抽样测试
 *
 * 每轮先写完所有分段的采样点，再从头统一读取，确保地址混叠、错误的 rank/bank
 * 选择或后续写入破坏早期数据时能够被发现。第二轮使用第一轮图样的逐位反码，
 * 使每个采样单元的数据位在两轮中都经历相反电平。
 */
static int test_sampled_range(uintptr_t start, uintptr_t end) {
  uintptr_t size = end - start;
  uintptr_t segment_count = (size - 1) / SAMPLE_SEGMENT_SIZE + 1;

  printf("[memtest] sampled range test start: %u segments\n",
         (uint32_t)segment_count);

  for (int inverted = 0; inverted <= 1; inverted++) {
    for (uintptr_t segment = 0; segment < segment_count; segment++) {
      uintptr_t segment_start;
      uintptr_t segment_end;
      segment_bounds(start, end, segment, &segment_start, &segment_end);

      for (uint32_t sample = 0; sample < SAMPLES_PER_SEGMENT; sample++) {
        uintptr_t addr =
          segment_sample(segment_start, segment_end, segment, sample);
        *(volatile uint32_t *)addr = sampled_pattern(addr, inverted);
      }
    }

    for (uintptr_t segment = 0; segment < segment_count; segment++) {
      uintptr_t segment_start;
      uintptr_t segment_end;
      segment_bounds(start, end, segment, &segment_start, &segment_end);

      for (uint32_t sample = 0; sample < SAMPLES_PER_SEGMENT; sample++) {
        uintptr_t addr =
          segment_sample(segment_start, segment_end, segment, sample);
        uint32_t expected = sampled_pattern(addr, inverted);
        uint32_t actual = *(volatile uint32_t *)addr;
        if (actual != expected) {
          return fail("sample-pattern", 32, addr, expected, actual);
        }
      }
    }
  }

  printf("[memtest] sampled range test PASS\n");
  return 0;
}

/*
 * 连续 March 风格测试
 *
 * 只测试范围起始处最多 64 KiB 的连续窗口，避免对整个大容量 SDRAM 做高成本
 * 的逐字扫描。访问序列为：
 *
 *   1. 升序写入全 0；
 *   2. 升序读取全 0，再写入全 1；
 *   3. 降序读取全 1，再写入地址图样；
 *   4. 升序读取地址图样，再写入反相地址图样；
 *   5. 降序读取反相图样，最后清零。
 *
 * 写阶段与后续读阶段分离，并交替使用升序、降序遍历，可以检查相邻存储单元
 * 耦合、连续访问破坏前序数据，以及仅在特定访问方向或行切换时出现的故障。
 * 测试范围不足 64 KiB 时，窗口自动缩小到全部可用空间。
 */
static int test_contiguous(uintptr_t start, uintptr_t end) {
  uintptr_t available = end - start;
  uintptr_t test_size =
    available < CONTIGUOUS_TEST_SIZE ? available : CONTIGUOUS_TEST_SIZE;
  uintptr_t test_end = start + test_size;

  printf("[memtest] contiguous test start: %u bytes\n",
         (uint32_t)test_size);

  for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
    *(volatile uint32_t *)addr = 0x00000000u;
  }

  for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != 0x00000000u) {
      return fail("march-read-0-up", 32, addr, 0x00000000u, actual);
    }
    *(volatile uint32_t *)addr = 0xffffffffu;
  }

  for (uintptr_t cursor = test_end; cursor > start;) {
    uintptr_t addr = cursor - WORD_SIZE;
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != 0xffffffffu) {
      return fail("march-read-1-down", 32, addr, 0xffffffffu, actual);
    }
    *(volatile uint32_t *)addr = address_pattern(addr);
    cursor = addr;
  }

  for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
    uint32_t expected = address_pattern(addr);
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != expected) {
      return fail("march-read-address-up", 32, addr, expected, actual);
    }
    *(volatile uint32_t *)addr = ~expected;
  }

  for (uintptr_t cursor = test_end; cursor > start;) {
    uintptr_t addr = cursor - WORD_SIZE;
    uint32_t expected = ~address_pattern(addr);
    uint32_t actual = *(volatile uint32_t *)addr;
    if (actual != expected) {
      return fail("march-read-inverse-down", 32, addr, expected, actual);
    }
    *(volatile uint32_t *)addr = 0x00000000u;
    cursor = addr;
  }

  printf("[memtest] contiguous test PASS\n");
  return 0;
}

/*
 * 8/16/32 位混合粒度测试
 *
 * 测试集中在最多 4 KiB 的连续窗口中。首先用 32 位地址图样建立基准内容；
 * 随后分四轮覆盖 byte lane 0..3，再分两轮覆盖低、高 halfword。每一轮都先
 * 写完整个窗口，再使用 32 位读取统一校验，因此既能确认目标 lane 已更新，
 * 也能确认未选中的 lane 和相邻字没有被窄写误伤。
 *
 * 最后分别使用 32、8、16 位读取同一份内容，检查不同访问宽度观察到的小端
 * 排列是否一致。测试范围不足 4 KiB 时自动缩小，但至少包含一个完整 32 位字。
 */
static int test_mixed_width(uintptr_t start, uintptr_t end) {
  uintptr_t available = end - start;
  uintptr_t test_size =
    available < MIXED_WIDTH_TEST_SIZE ? available : MIXED_WIDTH_TEST_SIZE;
  uintptr_t test_end = start + test_size;

  printf("[memtest] mixed-width test start: %u bytes\n",
         (uint32_t)test_size);

  for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
    *(volatile uint32_t *)addr = address_pattern(addr);
  }

  for (uint32_t lane = 0; lane < 4; lane++) {
    for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
      *(volatile uint8_t *)(addr + lane) = byte_pattern(addr, lane);
    }
    for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
      uint32_t expected = mixed_expected(addr, lane + 1, 0);
      uint32_t actual = *(volatile uint32_t *)addr;
      if (actual != expected) {
        return fail("mixed-byte-write", 8, addr + lane, expected, actual);
      }
    }
  }

  for (uint32_t half = 0; half < 2; half++) {
    for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
      *(volatile uint16_t *)(addr + half * 2) = half_pattern(addr, half);
    }
    for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
      uint32_t expected = mixed_expected(addr, 4, half + 1);
      uint32_t actual = *(volatile uint32_t *)addr;
      if (actual != expected) {
        return fail("mixed-half-write", 16, addr + half * 2,
                    expected, actual);
      }
    }
  }

  for (uintptr_t addr = start; addr < test_end; addr += WORD_SIZE) {
    uint32_t expected = mixed_expected(addr, 4, 2);
    uint32_t actual_word = *(volatile uint32_t *)addr;
    if (actual_word != expected) {
      return fail("mixed-word-read", 32, addr, expected, actual_word);
    }

    for (uint32_t lane = 0; lane < 4; lane++) {
      uint32_t expected_byte = (expected >> (lane * 8)) & 0xffu;
      uint32_t actual = *(volatile uint8_t *)(addr + lane);
      if (actual != expected_byte) {
        return fail("mixed-byte-read", 8, addr + lane,
                    expected_byte, actual);
      }
    }

    for (uint32_t half = 0; half < 2; half++) {
      uint32_t expected_half = (expected >> (half * 16)) & 0xffffu;
      uint32_t actual = *(volatile uint16_t *)(addr + half * 2);
      if (actual != expected_half) {
        return fail("mixed-half-read", 16, addr + half * 2,
                    expected_half, actual);
      }
    }
  }

  printf("[memtest] mixed-width test PASS\n");
  return 0;
}

int main(void) {
  uintptr_t raw_start = (uintptr_t)TEST_START;
  uintptr_t raw_end = (uintptr_t)TEST_END;

  /*
   * 起点向上、终点向下收缩到 32 位自然对齐边界。先检查加法是否溢出，
   * 再检查对齐后的区间是否至少包含一个完整字；任何非法情况都必须发生在
   * 第一次破坏性写入之前。
   */
  if (raw_start > UINTPTR_MAX - (WORD_SIZE - 1)) {
    return range_fail(raw_start, raw_end);
  }

  uintptr_t start = (raw_start + WORD_SIZE - 1) & ~(WORD_SIZE - 1);
  uintptr_t end = raw_end & ~(WORD_SIZE - 1);
  if (raw_start >= raw_end || start >= end || end - start < WORD_SIZE) {
    return range_fail(raw_start, raw_end);
  }

  printf("[memtest] range [0x%08x, 0x%08x), %u KiB\n",
         (uint32_t)start, (uint32_t)end,
         (uint32_t)((end - start) / 1024u));

  /*
   * 先执行定位能力最强、访问量最小的测试。发现错误后使用短路逻辑立即退出，
   * 避免后续阶段覆盖故障地址，并让日志只保留最接近根因的首个错误。
   */
  if (test_data_bus(start) != 0 ||
      test_address_bus(start, end) != 0 ||
      test_sampled_range(start, end) != 0 ||
      test_contiguous(start, end) != 0 ||
      test_mixed_width(start, end) != 0) {
    return 1;
  }

  printf("[memtest] all tests PASS\n");
  return 0;
}
