# RISC-V core

This component owns RTL and independent hardware verification/tools.
`make check`, `make verilog`, `make perf`, `make synth`, `make formal-icache`
forward to the corresponding hardware tools; RVE=1 selects RV32E, RVE=0 RV32I.
All products are under build/. `make verilog` exports the SoC integration top
ysyx_25080230, keeping its fixed 0x30000000 reset vector.

`make sim-iverilog IMG=/core.bin` uses a separate CoreBus test top with the same
processor implementation and retirement debug interface. RAM starts at 0x80000000,
only UART is mapped, and ebreak/a0 terminates the test. There is no Boot ROM or status
mailbox. This is the core execution environment, not the SoC/CI netlist harness.

Offline analysis is under cachesim/ and requires an existing explicit insttrace.
No tool implicitly builds AM, NEMU or runner to acquire a workload.
