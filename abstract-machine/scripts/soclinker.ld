ENTRY(_start)

MEMORY {
  FLASH (rx) : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM (rwx): ORIGIN = 0x0f000000, LENGTH = 8K
}

_flash_end = ORIGIN(FLASH) + LENGTH(FLASH);
_sram_end = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS {
  /* ROM */
  . = ORIGIN(FLASH);

  .text : {
    *(entry)
    *(.text*)
    _etext = .;
  } > FLASH

  .rodata : {
    *(.rodata*)
  } > FLASH

  /* RAM */
  . = ORIGIN(SRAM);

  .data : {
    _data = .;
    *(.data*)
    *(.sdata*)
    _edata = .;
  } > SRAM AT> FLASH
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

  ASSERT(_data_load + SIZEOF(.data) <= _flash_end, "ROM overflow")
}
