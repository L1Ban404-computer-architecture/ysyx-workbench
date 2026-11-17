MEMORY {
  flash (rx)  : ORIGIN = __am_image_load_base, LENGTH = __am_image_max_size
  sram  (rwx) : ORIGIN = __am_sram_base,       LENGTH = __am_sram_size
  sdram (rwx) : ORIGIN = __am_sdram_base,      LENGTH = __am_sdram_size
}
