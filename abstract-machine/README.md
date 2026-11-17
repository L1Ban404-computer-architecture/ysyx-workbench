# AbstractMachine

AM builds user programs into ELF/raw bin images. It uses `ISA=riscv32e|riscv32`
and `PLATFORM=core|soc`; defaults are riscv32e/core. Applications provide NAME and
SRCS and include `$(AM_HOME)/Makefile`. Targets: image, archive, print-image and clean.
`print-image` returns only the absolute final bin path, for orchestration.

Build with `make -C /application ISA=riscv32e PLATFORM=core image`.
Objects/libraries/images are separated by `<ISA>-<PLATFORM>`. The default cross prefix
is riscv64-linux-gnu-, overridable with CROSS_COMPILE. AM supplies freestanding ILP32
compatibility headers and integer helpers; no host glibc changes are needed.

Both environments share `am/src/platform/`. Generated platform.h/platform.mk live
under `build/<PLATFORM>/platform/`, produced by the workspace platform component.
AM does not depend on runner headers or maintain its own Kconfig.
core has RAM/UART and starts directly; soc retains Flash/SRAM/SDRAM boot and devices.
Device presence is controlled by platform macros. halt uses a0/ebreak, without a
simulator-specific status mailbox.

The only ARCH compatibility is isolated in scripts/ci-arch.mk, translating the two
assessment aliases into ISA/PLATFORM. Native sources remain as source material.

Ordinary AM builds do not provide run/wave targets. Use the separate `run.mk`:
`make -f "$AM_HOME/run.mk" APP=/application ISA=riscv32e PLATFORM=core DUT=npc REF=nemu run`.
That file builds the image, selected libraries and runner, then passes absolute paths
on the executable command line. See the workspace README for model choices and logs.
