# soclib

Full ysyxSoC/NVBoard DUT; build/named ISA/ysyxsoc.so.

Use `make build ISA=riscv32e` or `make lint ISA=riscv32e`. RV32I uses ISA=riscv32.
The library consumes riscv-core and the runner C API, with a fixed local platform.h.
It does not consume platform or launch runner. Use abstract-machine/run.mk to execute.
