ENTRY(_start)
PHDRS { text PT_LOAD; data PT_LOAD; }

SECTIONS {
  /* ROM 定义 */
  _rom_start = 0x20000000;
  _rom_size = 0x1000;
  _rom_end = _rom_start + _rom_size;
  /* 程序段定义 */
  . = _rom_start;
  .text : {
    *(entry)
    *(.text*)
    etext = .;
    _etext = .;
  } : text
  /* 只读数据段定义 */
  .rodata : {
    *(.rodata*)
  } : data
  /* 数据段定义 */
  .data : {
    _data = .;
    *(.data*)
    edata = .;
  } : data
  ASSERT(. < _rom_end, "ROM overflow: .text section exceeds ROM boundary")


  /* RAM 定义 */
  _ram_start = 0x0f000000;
  _ram_size  = 0x2000;
  _ram_end   = _ram_start + _ram_size;
  /* BSS */
  . = _ram_start;
  .bss (NOLOAD) : {
    _bss_start = .;
    *(.bss*)
    *(.sbss*)
    *(.scommon)
    _bss_end = .;
  } : data
  /* 堆 */
  . = _bss_end;
  _heap_start = ALIGN(8);
  _stack_size = 0x1000;
  _stack_end = _ram_end;
  _stack_start = _stack_end - _stack_size;
  _heap_end = _stack_start;
  /* 栈指针 */
  _stack_pointer = _stack_end;
  /* 全局 heap / end 变量 */
  _end = _heap_start;
  end  = _heap_start;
}
