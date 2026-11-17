# NPC components

- riscv-core: RTL, Verilog export, synthesis, four-state/formal checks and offline tools.
- corelib: runner DUT library, fixed 0x80000000 RAM and UART, no CLINT/SDL/bootloader.
- soclib: runner DUT library integrating riscv-core, ysyxSoC and NVBoard.

Libraries accept ISA=riscv32e|riscv32 and consume only runner's public API.
They keep fixed hardware layout declarations locally and never read platform configs.
RTL libraries support DUT only. The parent Makefile does not orchestrate execution.
See each component and the workspace README for entrypoints.
