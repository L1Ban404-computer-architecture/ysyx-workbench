# Vendored Kconfig tools

This directory is a self-contained copy of the Kconfig `conf`/`mconf` sources
used by NEMU and originally derived from the Linux kernel. The local Makefile
only supplies the host-tool build rules needed by riscv-runner.

Individual source files retain their upstream copyright notices and SPDX
identifiers. Most files are `GPL-2.0`; files marked `GPL-2.0+` may be used under
GPL version 2 or any later version. A copy of GPL version 2 is provided in
`COPYING`. These notices apply to this vendored directory and do not assign a
license to riscv-runner's original source code.
