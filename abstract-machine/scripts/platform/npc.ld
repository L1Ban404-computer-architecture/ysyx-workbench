ENTRY(_start)
SECTIONS {
  .text ORIGIN(ram) : { KEEP(*(entry)) *(.text .text.*) } > ram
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
  __am_exit = ORIGIN(ram) + LENGTH(ram) - 4;
  _stack_pointer = (__am_exit & ~15);
  _stack_bottom = _stack_pointer - 0x8000;
  _heap_end = _stack_bottom;
  end = _heap_start;
  _end = _heap_start;
  /DISCARD/ : { *(.eh_frame .eh_frame.* .comment) }
}
ASSERT(_start == ORIGIN(ram), "entry must be at RAM base")
ASSERT(_heap_start < _heap_end, "image leaves no heap or stack")
