ENTRY(_start)

MEMORY {
  FLASH (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  SRAM  (rwx) : ORIGIN = 0x0f000000, LENGTH = 8K
  PSRAM (rwx) : ORIGIN = 0x80000000, LENGTH = 4M
  SDRAM (rwx) : ORIGIN = 0xa4000000, LENGTH = 128M
}

_flash_end  = ORIGIN(FLASH)  + LENGTH(FLASH);
_sram_end   = ORIGIN(SRAM)   + LENGTH(SRAM);
_psram_end  = ORIGIN(PSRAM)  + LENGTH(PSRAM);
_sdram_end  = ORIGIN(SDRAM)  + LENGTH(SDRAM);

/* 必须确保每个写入flash的段大小都是8的整数倍，以便 bootloader 以8字节为单位快速加载 */
SECTIONS {
  /* FLASH */
  . = ORIGIN(FLASH);

  . = ALIGN(8);
  .entry : {
    KEEP(*(.entry))
    KEEP(*(.entry.fsbl))
    . = ALIGN(8);
  } > FLASH

  /* SRAM */
  . = ORIGIN(SRAM);

  . = ALIGN(8);
  .entry.ssbl : {
    KEEP(*(.entry.ssbl))
    . = ALIGN(8);
  } > SRAM AT> FLASH
  _ssbl_start = ADDR(.entry.ssbl);
  _ssbl_end   = ADDR(.entry.ssbl) + SIZEOF(.entry.ssbl);
  _ssbl_load = LOADADDR(.entry.ssbl);

  /* 超小程序专用 */
  /* . = ALIGN(8);
  .text : {
    *(.text*)
    . = ALIGN(8);
  } > SRAM AT> FLASH
  _text_start = ADDR(.text);
  _text_end   = ADDR(.text) + SIZEOF(.text);
  _text_load = LOADADDR(.text); */

  /* SDRAM */
  . = ORIGIN(SDRAM);

  . = ALIGN(8);
  .text : {
    *(.text*)
    . = ALIGN(8);
  } > SDRAM AT> FLASH
  _text_start = ADDR(.text);
  _text_end   = ADDR(.text) + SIZEOF(.text);
  _text_load = LOADADDR(.text);

  . = ALIGN(8);
  .rodata : {
    *(.rodata*)
    . = ALIGN(8);
  } > SDRAM AT> FLASH
  _rodata_start = ADDR(.rodata);
  _rodata_end   = ADDR(.rodata) + SIZEOF(.rodata);
  _rodata_load = LOADADDR(.rodata);

  . = ALIGN(8);
  .data : {
    *(.data*)
    *(.sdata*)
    . = ALIGN(8);
  } > SDRAM AT> FLASH
  _data_start = ADDR(.data);
  _data_end   = ADDR(.data) + SIZEOF(.data);
  _data_load = LOADADDR(.data);

  . = ALIGN(8);
  .bss (NOLOAD) : {
    *(.bss*)
    *(.sbss*)
    . = ALIGN(8);
  } > SDRAM
  _bss_start = ADDR(.bss);
  _bss_end   = ADDR(.bss) + SIZEOF(.bss);

  _heap_start = ALIGN(8);
  _heap_end   = _sdram_end;

  _stack_pointer = _sram_end;
}
