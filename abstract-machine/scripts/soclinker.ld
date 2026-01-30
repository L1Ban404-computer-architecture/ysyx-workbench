ENTRY(_start)

/* MEMORY {
  FLASH (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM  (rwx) : ORIGIN = 0x0f000000, LENGTH = 8K
  PSRAM (rwx) : ORIGIN = 0x80000000, LENGTH = 4M
} */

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
    . = ALIGN(4);
    _text = .;
    *(.text*)
    . = ALIGN(4);
    _etext = .;
  } > PSRAM AT> FLASH
  _text_load = LOADADDR(.text);

  .rodata : {
  . = ALIGN(4);
  _rodata_start = .;
  *(.rodata*)
  . = ALIGN(4);
  _rodata_end = .;
  } > PSRAM AT> FLASH
  _rodata_load = LOADADDR(.rodata);

  .data : {
    . = ALIGN(4);
    _data = .;
    *(.data*)
    *(.sdata*)
    . = ALIGN(4);
    _edata = .;
  } > PSRAM AT> FLASH
  _data_load = LOADADDR(.data);

  .bss (NOLOAD) : {
    . = ALIGN(4);
    _bss_start = .;
    *(.bss*)
    *(.sbss*)
    . = ALIGN(4);
    _bss_end = .;
  } > PSRAM

  _heap_start = ALIGN(8);
  _heap_end   = _psram_end;

  /* SRAM */
  /* _stack_pointer = _sram_end; */
  _stack_pointer = _psram_end;
}
