# Repository Guidelines

## Project Structure & Module Organization

`am/` contains the AbstractMachine API and platform implementations. Public headers live in `am/include/`; platform code is under `am/src/native/` and `am/src/riscv-runner/`. `klib/` provides the freestanding C library through `klib/include/` and `klib/src/`. Build composition, ISA settings, linker scripts, and platform rules are in `scripts/`. Standalone image utilities and contract checks belong in `tools/`. Consumer workloads and tests are maintained in the sibling `am-kernels/` project.

Generated objects and images go under each caller's `build/` directory and must not be committed.

## Build, Test, and Development Commands

Set `AM_HOME` to this repository before building a consumer:

```sh
export AM_HOME="$PWD"
make -C ../am-kernels/kernels/hello ARCH=native image
make -C ../am-kernels/kernels/hello ARCH=native run
```

`image` builds the ELF (and a `.bin` for runner); `archive` builds only the project library. `clean-all` recursively removes build outputs and should be used deliberately.

Validate runner changes by building a consumer with `ARCH=riscv32e-npc image` and executing it through the runner binary with npc and nemu. See the workbench root README for the complete build and differential validation commands.

Native builds require GCC, GNU Make, and SDL2 development tools. Runner builds require the `riscv64-linux-gnu-` toolchain with RV32 multilib and bare-metal C headers, or a compatible `CROSS_COMPILE` override. Shared workspace orchestration requests publication from runner; AM consumes `../riscv-runner/api/generated/<platform>/rv_contract.{mk,h}`; override its location with `RISCV_RUNNER_HOME` when needed.

## Coding Style & Naming Conventions

Match nearby code: two-space indentation in C/C++ and Python, braces on the same line, and short explanatory comments for hardware or ABI constraints. Use `snake_case` for functions and local variables, `UPPER_SNAKE_CASE` for macros/configuration, and existing `__am_*` prefixes for internal AM symbols. Keep Make recipes tab-indented and group platform-specific logic in the corresponding `scripts/` or `am/src/` subtree. Builds enable `-Wall -Werror`; there is no repository-wide formatter, so avoid unrelated reformatting.

## Testing Guidelines

Use existing `am-kernels` workloads for native execution and runner differential validation. Rebuild images for the active contract ISA and check runner exit status and diagnostics. Keep artifacts under `build/`; system tests use Make targets and retain automatic tracer commits.

## Commit & Pull Request Guidelines

History favors concise, imperative subjects, sometimes with a scope or Conventional Commit prefix, for example `fix(klib): ...`, `runner: ...`, or `docs: ...`. Keep each commit focused. Pull requests should explain the affected architecture/platform, behavioral impact, commands run, and any runner-contract assumptions. Link relevant issues; include logs for build failures and screenshots only for visible native GPU changes.
