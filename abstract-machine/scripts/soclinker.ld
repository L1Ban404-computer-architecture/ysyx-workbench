ENTRY(_start)

MEMORY {
  FLASH (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM  (rwx) : ORIGIN = 0x0f000000, LENGTH = 8K
  PSRAM (rwx) : ORIGIN = 0x80000000, LENGTH = 4M
}

_flash_end  = ORIGIN(FLASH)  + LENGTH(FLASH);
_psram_end  = ORIGIN(PSRAM)  + LENGTH(PSRAM);
_sram_end   = ORIGIN(SRAM)   + LENGTH(SRAM);

SECTIONS {
  /* FLASH */
  . = ORIGIN(FLASH);

  .entry : {
    KEEP(*(.entry))
    KEEP(*(.entry._bootloader))
  } > FLASH

  /* PSRAM */
  . = ORIGIN(PSRAM);

  .text : {
    . = ALIGN(8);
    _text = .;
    *(.text*)
    . = ALIGN(4);
    _etext = .;
  } > PSRAM AT> FLASH
  _text_start = ADDR(.text);
  _text_end   = ADDR(.text) + SIZEOF(.text);
  _text_load = LOADADDR(.text);

  .rodata : {
  . = ALIGN(8);
  /* _rodata_start = .; */
  *(.rodata*)
  . = ALIGN(8);
  /* _rodata_end = .; */
  } > PSRAM AT> FLASH
  _rodata_start = ADDR(.rodata);
  _rodata_end   = ADDR(.rodata) + SIZEOF(.rodata);
  _rodata_load = LOADADDR(.rodata);

  .data : {
    . = ALIGN(8);
    _data = .;
    *(.data*)
    *(.sdata*)
    . = ALIGN(8);
    _edata = .;
  } > PSRAM AT> FLASH
  _data_load = LOADADDR(.data);

  .bss (NOLOAD) : {
    . = ALIGN(8);
    _bss_start = .;
    *(.bss*)
    *(.sbss*)
    . = ALIGN(8);
    _bss_end = .;
  } > PSRAM

  _heap_start = ALIGN(8);
  _heap_end   = _psram_end;

  /* SRAM */
  /* _stack_pointer = _sram_end; */
  _stack_pointer = _sram_end;
}
