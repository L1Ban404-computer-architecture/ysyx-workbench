#!/usr/bin/env bash
set -euo pipefail

# Adapted from https://github.com/sashimi-yzh/ysyx-submit-test/blob/master/init.sh
repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd "$repo_root"

# Print exports for the calling shell, following the template's variable names.
# usage: addenv env_name path
addenv() {
  printf 'export %s=%q\n' "$1" "$(readlink -f "$2")"
}

# usage: init repository branch directory commit
init() {
  local repository=$1 branch=$2 directory=$3 commit=$4
  if [[ ! -e "$directory" ]]; then
    git clone --branch "$branch" "https://github.com/$repository.git" "$directory"
    git -C "$directory" checkout --detach "$commit"
  fi

  local actual
  actual=$(git -C "$directory" rev-parse HEAD)
  if [[ "$actual" != "$commit" ]]; then
    printf '%s: expected %s, found %s; existing checkout retained\n' \
      "$directory" "$commit" "$actual" >&2
    return 1
  fi
  printf '%s: %s\n' "$directory" "$actual"
}

init_hardware() {
  git submodule update --init -- rt-thread-am ysyxSoC
  local directory patch
  for directory in rt-thread-am ysyxSoC; do
    patch="$repo_root/patch/$directory/0001-runner-assessment.patch"
    if git -C "$directory" apply --reverse --check "$patch" >/dev/null 2>&1; then
      continue
    fi
    if [[ -n "$(git -C "$directory" status --porcelain --ignore-submodules=all)" ]]; then
      printf '%s: local changes retained; cannot apply assessment patch\n' "$directory" >&2
      return 1
    fi
    git -C "$directory" apply "$patch"
  done
  make -C ysyxSoC dev-init
}

usage() {
  printf 'Usage: ./init.sh [all|hardware|am-kernels|nvboard|nemu|abstract-machine|npc|env]\n'
  printf 'Environment: eval "$(bash init.sh env)"\n'
}

if (( $# > 1 )); then
  usage >&2
  exit 2
fi

case "${1:-all}" in
  all)
    bash "$repo_root/init.sh" hardware
    bash "$repo_root/init.sh" am-kernels
    bash "$repo_root/init.sh" nvboard
    ;;
  hardware)
    init_hardware
    ;;
  am-kernels)
    init NJU-ProjectN/am-kernels ci am-kernels 2f41d522577df09449ff30d7cd59ef52501ef474
    ;;
  nvboard)
    init NJU-ProjectN/nvboard no-gui nvboard d161328b84af78405153de0daf9508b976a1b8cc
    addenv NVBOARD_HOME nvboard
    ;;
  nemu)
    addenv NEMU_HOME nemu
    ;;
  abstract-machine)
    addenv AM_HOME abstract-machine
    ;;
  npc)
    addenv NPC_HOME npc
    ;;
  env)
    addenv YSYX_HOME .
    addenv NEMU_HOME nemu
    addenv AM_HOME abstract-machine
    addenv NPC_HOME npc
    addenv NVBOARD_HOME nvboard
    ;;
  -h|--help)
    usage
    ;;
  *)
    usage >&2
    exit 2
    ;;
esac
