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
/******************************************/
  .data.extra : {
      . = ALIGN(8);
      _data_extra = .;

      /* section information for finsh shell */
      __fsymtab_start = .;
      KEEP(*(FSymTab))
      __fsymtab_end = .;
      . = ALIGN(8);
      __vsymtab_start = .;
      KEEP(*(VSymTab))
      __vsymtab_end = .;
      . = ALIGN(8);

      /* section information for initial. */
      . = ALIGN(8);
      __rt_init_start = .;
      KEEP(*(SORT(.rti_fn*)))
      __rt_init_end = .;
      . = ALIGN(8);

      __rt_utest_tc_tab_start = .;
      KEEP(*(UtestTcTab))
      __rt_utest_tc_tab_end = .;

      . = ALIGN(8);
      __am_apps_data_start = .;
      *(__am_apps.data*)
      *(__am_apps.sdata*)
      __am_apps_data_end = .;

      . = ALIGN(8);
      _edata_extra = .;
    } > PSRAM AT> FLASH
    _data_extra_load = LOADADDR(.data.extra);
/******************************************/
  .data : {
    . = ALIGN(4);
    _data = .;
    *(.data*)
    *(.sdata*)
    . = ALIGN(4);
    _edata = .;
  } > PSRAM AT> FLASH
  _data_load = LOADADDR(.data);

/******************************************/
  .bss.extra (NOLOAD) : {
    . = ALIGN(8);
    __am_apps_bss_start = .;
    *(__am_apps.bss*)
    *(__am_apps.sbss*)
    *(__am_apps.scommon*)
    __am_apps_bss_end = .;
    . = ALIGN(8);
  } > PSRAM
/******************************************/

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
