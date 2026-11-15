#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 scripts/init-deps.py "${1:-all}"
