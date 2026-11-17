# NEMU model

`make ISA=riscv32e PLATFORM=core` builds `build/riscv32e-core/nemu.so`.
ISA accepts riscv32e/riscv32; PLATFORM accepts core/soc. NEMU uses the current
configuration owned by platform, with generated headers under its own build tree.
There is one model implementation, not separate core/soc source projects.

Host build options use normal CXXFLAGS/LDFLAGS. Kconfig and fixdep are owned by platform.
The only runner dependency is its public API. ABI v15 supports both DUT and REF,
including behavior replay for skip-difftest. Devices are functional for DUT and replay-only
for REF; core enables only UART, while soc preserves the existing device models.

Use abstract-machine/run.mk for application/model/runner orchestration. This Makefile
only builds/cleans the shared model and retains the workspace's compile NEMU tracer.
