ENTRY(_start)
SECTIONS {
  .text __am_image_load_base : {
    . = __am_reset_vector - __am_image_load_base;
    KEEP(*(entry)) *(.text .text.*)
  } > ram
  .rodata : ALIGN(8) { *(.rodata .rodata.* .srodata .srodata.*) } > ram
  .data : ALIGN(16) {
    PROVIDE(__global_pointer$ = . + 0x800);
    *(.data .data.* .sdata .sdata.*)
  } > ram
  .bss (NOLOAD) : ALIGN(16) {
    _bss_start = .;
    *(.bss .bss.* .sbss .sbss.*) *(COMMON)
    _bss_end = .;
  } > ram
  _heap_start = ALIGN(_bss_end, 0x1000);
  _stack_pointer = ORIGIN(ram) + LENGTH(ram);
  _stack_bottom = _stack_pointer - 0x8000;
  _heap_end = _stack_bottom;
  end = _heap_start;
  _end = _heap_start;
  /DISCARD/ : { *(.eh_frame .eh_frame.* .comment) }
}
ASSERT(__am_reset_vector >= __am_image_load_base, "reset PC precedes image load base")
ASSERT(_start == __am_reset_vector, "entry must match reset PC")
ASSERT(LOADADDR(.data) + SIZEOF(.data) <= __am_image_load_base + __am_image_max_size,
       "image exceeds the configured load window")
ASSERT(_heap_start < _heap_end, "image leaves no heap or stack")
