#!/usr/bin/env python3
"""Initialize pinned official dependencies without changing shell configuration."""
import json
import pathlib
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
manifest = json.loads((root / "SOURCES.json").read_text())
selection = sys.argv[1] if len(sys.argv) > 1 else "all"
if selection not in {"all", "hardware", *manifest["dependencies"]}:
  raise SystemExit("usage: ./init.sh [all|hardware|am-kernels|nvboard]")
if selection in {"all", "hardware"}:
  subprocess.run(["git", "submodule", "update", "--init", "--", "rt-thread-am", "ysyxSoC"], cwd=root, check=True)
  for name in ("rt-thread-am", "ysyxSoC"):
    patch = root / "patch" / name / "0001-runner-assessment.patch"
    directory = root / name
    applied = subprocess.run(["git", "apply", "--reverse", "--check", str(patch)],
                             cwd=directory, stdout=subprocess.DEVNULL,
                             stderr=subprocess.DEVNULL).returncode == 0
    if not applied:
      dirty = subprocess.check_output(["git", "status", "--porcelain", "--ignore-submodules=all"], cwd=directory)
      if dirty:
        raise SystemExit(f"{name}: local changes retained; cannot apply assessment patch")
      subprocess.run(["git", "apply", str(patch)], cwd=directory, check=True)
  subprocess.run(["make", "-C", "ysyxSoC", "dev-init"], cwd=root, check=True)
for name, spec in manifest["dependencies"].items():
  if selection not in {"all", name}:
    continue
  directory = root / name
  if not directory.exists():
    subprocess.run(["git", "clone", "--branch", spec["ref"], spec["url"], name], cwd=root, check=True)
    subprocess.run(["git", "checkout", "--detach", spec["commit"]], cwd=directory, check=True)
  actual = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=directory, text=True).strip()
  if actual != spec["commit"]:
    raise SystemExit(f"{name}: expected {spec['commit']}, found {actual}; existing checkout retained")
  print(f"{name}: {actual}")
