ENTRY(_start)

MEMORY {
  MROM (rx) : ORIGIN = 0x20000000, LENGTH = 4K
  SRAM (rwx): ORIGIN = 0x0f000000, LENGTH = 8K
}

_mrom_end = ORIGIN(MROM) + LENGTH(MROM);
_sram_end = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS {
  /* ROM */
  . = ORIGIN(MROM);

  .text : {
    *(entry)
    *(.text*)
    _etext = .;
  } > MROM

  .rodata : {
    *(.rodata*)
  } > MROM

  /* RAM */
  . = ORIGIN(SRAM);

  .data : {
    _data = .;
    *(.data*)
    *(.sdata*)
    _edata = .;
  } > SRAM AT> MROM
  _data_load = LOADADDR(.data);

  .bss (NOLOAD) : {
    _bss_start = .;
    *(.bss*)
    *(.sbss*)
    _bss_end = .;
  } > SRAM

  _stack_end   = _sram_end;
  _stack_start = _stack_end - 0x1000;
  _stack_pointer = _stack_end;
  _heap_start = ALIGN(8);
  _heap_end = _stack_start;

  ASSERT(_data_load + SIZEOF(.data) <= _mrom_end, "ROM overflow")
}
