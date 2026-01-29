void bootloader() {
  extern char _data_load[], _data[], _edata[];
  extern char _bss_start[], _bss_end[];
  for (char *d = _data, *s = _data_load; d < _edata;)
    *d++ = *s++;
  for (char *b = _bss_start; b < _bss_end;)
    *b++ = 0;
}