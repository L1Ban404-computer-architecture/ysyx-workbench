#!/usr/bin/env bash
set -euo pipefail

# Initialize the version-pinned workbench dependencies.  Verification projects
# are independent repositories; see README.md for their clone URLs.
target="${1:-all}"
case "$target" in
  all)
    git submodule update --init --recursive
    ;;
  riscv-core|mini-soc|riscv-nemu|riscv-runner|am-kernels|abstract-machine|abstract-machine-back|nvboard|ysyxSoC)
    git submodule update --init --recursive "$target"
    ;;
  *)
    echo "usage: $0 [all|riscv-core|mini-soc|riscv-nemu|riscv-runner|am-kernels|abstract-machine|abstract-machine-back|nvboard|ysyxSoC]" >&2
    exit 2
    ;;
esac
