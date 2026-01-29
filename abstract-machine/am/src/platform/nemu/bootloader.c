__attribute__((section(".entry._bootloader"), used)) void _bootloader() {
  extern char _text_load[], _text[], _etext[];
  for (char *d = _text, *s = _text_load; d < _etext;)
    *d++ = *s++;

  extern char _rodata_load[], _rodata_start[], _rodata_end[];
  for (char *d = _rodata_start, *s = _rodata_load; d < _rodata_end;)
    *d++ = *s++;

  extern char _data_load[], _data[], _edata[];
  for (char *d = _data, *s = _data_load; d < _edata;)
    *d++ = *s++;

  extern char _bss_start[], _bss_end[];
  for (char *b = _bss_start; b < _bss_end;)
    *b++ = 0;
}