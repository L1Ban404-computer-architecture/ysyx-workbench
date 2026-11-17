# Four-state core test

Run `make -C npc/riscv-core sim-iverilog IMG=/absolute/program.bin` from the workspace.
The test top exposes CoreBus request/response and retirement signals. Yosys/slang
lowers interfaces to a flat Verilog module; Icarus runs that module with the HDL RAM/UART.
No host model, platform configuration, Boot ROM or AM status mailbox is used.

RAM is 128 MiB at 0x80000000; bytes not in the binary remain X. UART is at 0x10000000.
Instruction flush suppresses old responses while preserving new same-cycle requests.
The monitor tracks retired writes to a0 and checks its value on a retired ebreak.
Unknown controls, nonzero/unknown exit values, unmapped accesses and timeouts fail.
MAX_CYCLES bounds execution; WAVE optionally names a VCD/FST file.
