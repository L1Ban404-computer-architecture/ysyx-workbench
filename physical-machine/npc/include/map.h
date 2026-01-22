#include <common.h>
// 地址映射表结构
typedef struct AddressRange {
  uint32_t start;
  uint32_t end;
  const char *name;
  bool is_memory;
} AddressRange;
// 地址映射表定义
static const AddressRange addr_map[] = {
    {0x02000000, 0x0200ffff, "CLINT", false},
    {0x0f000000, 0x0fffffff, "SRAM", true},
    {0x10000000, 0x10000fff, "UART", false},
    {0x20000000, 0x20000fff, "MROM", true},
    {0x21000000, 0x211fffff, "VGA", false},
    {0x30000000, 0x3fffffff, "Flash", true},
    {0x40000000, 0x7fffffff, "ChipLink MMIO", false},
    {0x80000000, 0x9fffffff, "PSRAM", true},
    {0xa0000000, 0xbfffffff, "SDRAM", true},
    {0xc0000000, 0xffffffff, "ChipLink MEM", true}};
