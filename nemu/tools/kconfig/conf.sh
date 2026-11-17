#!/usr/bin/env bash
set -euo pipefail

# Translate the CI's NEMU-local Kconfig path to the platform-owned profile.
if [[ ${1:-} == -s ]]; then
  shift
fi
if [[ $# != 2 || $1 != --olddefconfig || $2 != Kconfig ]]; then
  printf 'Usage: tools/kconfig/build/conf [-s] --olddefconfig Kconfig\n' >&2
  exit 2
fi

platform_home=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../../../../platform" && pwd)
exec make --no-print-directory -s -C "$platform_home" prepare PLATFORM="${PLATFORM:-core}"
