ENTRY(_start)

SECTIONS {
  /* 一级 bootloader 直接在 Flash 中执行。 */
  .bootloader_stage1 ORIGIN(flash) : {
    . = __am_reset_vector - __am_image_load_base;
    _bootloader_stage1_start = .;
    KEEP(*(entry))
    KEEP(*(.bootloader.stage1))
    _bootloader_stage1_end = .;
  } > flash
  _bootloader_stage1_load_start = LOADADDR(.bootloader_stage1);
  _bootloader_stage1_load_end = LOADADDR(.bootloader_stage1) + SIZEOF(.bootloader_stage1);

  /* 二级 bootloader 由一级从 Flash 搬到 SRAM 后执行。 */
  .bootloader_stage2 ORIGIN(sram) : {
    _bootloader_stage2_start = .;
    KEEP(*(.bootloader.stage2))
    _bootloader_stage2_end = .;
  } > sram AT> flash
  _bootloader_stage2_load_start = LOADADDR(.bootloader_stage2);
  _bootloader_stage2_load_end = LOADADDR(.bootloader_stage2) + SIZEOF(.bootloader_stage2);

  /* 应用指令和数据在 SDRAM 中运行，初始内容依次存放在 Flash。 */
  .text ORIGIN(sdram) : {
    _text_start = .;
    *(.text .text.*)
    *(.init .fini)
    _text_end = .;
  } > sdram AT> flash
  _text_load_start = LOADADDR(.text);
  _text_load_end = LOADADDR(.text) + SIZEOF(.text);

  .rodata : ALIGN(8) {
    _rodata_start = .;
    *(.rodata .rodata.*)
    *(.srodata .srodata.*)
    _rodata_end = .;
  } > sdram AT> flash
  _rodata_load_start = LOADADDR(.rodata);
  _rodata_load_end = LOADADDR(.rodata) + SIZEOF(.rodata);

  .data : ALIGN(16) {
    _data_start = .;
    PROVIDE(__global_pointer$ = . + 0x800);
    *(.sdata .sdata.*)
    *(.data .data.*)
    _data_end = .;
  } > sdram AT> flash
  _data_load_start = LOADADDR(.data);
  _data_load_end = LOADADDR(.data) + SIZEOF(.data);
  _flash_image_end = _data_load_end;

  /* BSS 不占用 Flash 镜像空间，由启动代码在进入 main 前清零。 */
  .bss (NOLOAD) : ALIGN(16) {
    _bss_start = .;
    *(.sbss .sbss.*)
    *(.bss .bss.*)
    *(COMMON)
    _bss_end = .;
  } > sdram

  /* 二级 bootloader 完成后返回 Flash 入口，运行时栈可复用整块 SRAM。 */
  _heap_start = ALIGN(_bss_end, 0x1000);
  _heap_end = ORIGIN(sdram) + LENGTH(sdram);
  _stack_bottom = ORIGIN(sram);
  _stack_pointer = ORIGIN(sram) + LENGTH(sram);
  end = _heap_start;
  _end = _heap_start;

  /DISCARD/ : {
    /* 裸机运行时不使用宿主异常展开和编译器注释段。 */
    *(.eh_frame .eh_frame.*)
    *(.comment)
  }
}

/* 将布局错误尽量提前到链接阶段，而不是留到硬件运行时表现为越界访问。 */
ASSERT(__am_reset_vector >= __am_image_load_base,
       "reset vector precedes image load base")
ASSERT(__am_reset_vector < __am_image_load_base + __am_image_max_size,
       "reset vector lies outside the image")
ASSERT(_start == __am_reset_vector,
       "entry section is not located at the reset vector")
ASSERT(_bootloader_stage2_start >= ORIGIN(sram) &&
       _bootloader_stage2_end <= ORIGIN(sram) + LENGTH(sram),
       "second-stage bootloader exceeds SRAM")
ASSERT(_flash_image_end <= __am_image_load_base + __am_image_max_size,
       "Flash image exceeds CONFIG_IMAGE_MAX_SIZE")
ASSERT(_text_start >= ORIGIN(sdram) && _bss_end <= ORIGIN(sdram) + LENGTH(sdram),
       "application image lies outside SDRAM")
ASSERT(_heap_start < _heap_end,
       "application data and BSS leave no room for heap")
ASSERT(_stack_bottom < _stack_pointer &&
       _stack_pointer <= ORIGIN(sram) + LENGTH(sram),
       "stack lies outside SRAM")
