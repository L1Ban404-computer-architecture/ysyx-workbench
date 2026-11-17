# AM collaboration guidelines

AM builds applications and libraries using ISA=riscv32e|riscv32 and PLATFORM=core|soc.
Both environments share am/src/platform/; platform macros control device presence and boot.
ISA scripts select compiler ISA/ABI independently of target address configuration.
The CI ARCH aliases are confined to scripts/ci-arch.mk.

AM consumes platform/consumer.mk and publishes generated C/Make files into its own build/.
Do not add runner/model compilation or execution to normal AM rules. run.mk is the separate
workspace orchestration entry, using print-image to query the final binary.

Keep generated files in build/, preserve user changes, and do not manually commit or push.
Use two-space C indentation and match neighboring Make/Python conventions. Validate with
small program builds and the root guide's targeted checks; this round excludes full regressions.
