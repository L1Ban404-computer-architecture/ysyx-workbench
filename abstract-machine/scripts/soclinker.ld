ENTRY(_start)

MEMORY {
  FLASH (rx) : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM (rwx): ORIGIN = 0x0f000000, LENGTH = 8K
  PSRAM (rwx): ORIGIN = 0x80000000, LENGTH = 4M
}

_flash_end = ORIGIN(FLASH) + LENGTH(FLASH);
_sram_end = ORIGIN(SRAM) + LENGTH(SRAM);
_psram_end = ORIGIN(PSRAM) + LENGTH(PSRAM);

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

  /* PSRAM */
  .data : {
    _data = .;
    *(.data*)
    *(.sdata*)
    _edata = .;
  } > PSRAM AT> FLASH
  _data_load = LOADADDR(.data);

  .bss (NOLOAD) : {
    _bss_start = .;
    *(.bss*)
    *(.sbss*)
    _bss_end = .;
  } > PSRAM

  _heap_start = ALIGN(8);
  _heap_end = _psram_end;

  /* SRAM */
  _stack_pointer = _sram_end;
}
