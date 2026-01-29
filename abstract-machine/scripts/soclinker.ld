ENTRY(_start)

MEMORY {
  FLASH (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM  (rwx) : ORIGIN = 0x0f000000, LENGTH = 8K
  PSRAM (rwx) : ORIGIN = 0x80000000, LENGTH = 4M
}

_flash_end  = ORIGIN(FLASH)  + LENGTH(FLASH);
_sram_end   = ORIGIN(SRAM)   + LENGTH(SRAM);
_psram_end  = ORIGIN(PSRAM)  + LENGTH(PSRAM);

SECTIONS {
  /* FLASH */
  . = ORIGIN(FLASH);

  .entry : {
    KEEP(*(.entry))
    KEEP(*(.entry._bootloader))
  } > FLASH

  /* SRAM */
  . = ORIGIN(SRAM);

  .text : {
    _text = .;
    *(.text*)
    _etext = .;
  } > SRAM AT> FLASH
  _text_load = LOADADDR(.text);
  ASSERT(_etext <= ORIGIN(SRAM) + LENGTH(SRAM), "ERROR: .text exceeds SRAM!")

  /* PSRAM */
  . = ORIGIN(PSRAM);

  .rodata : {
  _rodata_start = .;
  *(.rodata*)
  _rodata_end = .;
  } > PSRAM AT> FLASH
  _rodata_load = LOADADDR(.rodata);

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
  _heap_end   = _psram_end;

  _stack_pointer = _sram_end;
}
