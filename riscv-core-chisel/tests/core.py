#!/usr/bin/env python3
"""Run directed CPU retirement and precise-exception tests at several bus latencies."""
import argparse
from pathlib import Path
import shlex
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rve", choices=("0", "1"), required=True)
    parser.add_argument("--mill", default="mill")
    parser.add_argument("--build", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    build = args.build.resolve()
    build.mkdir(parents=True, exist_ok=True)
    subprocess.run(shlex.split(args.mill) + ["--no-server", "core.runMain", "riscv.CoreGenerate",
                   str(build), args.rve], cwd=root, check=True)
    subprocess.run(["verilator", "--cc", "--exe", "--build", "-j", "2", "--top-module", "RiscvCore",
                    "-Wno-fatal", "-Wno-WIDTHEXPAND", "-Wno-WIDTHTRUNC", "-Wno-TIMESCALEMOD",
                    "--Mdir", str(build / "obj"), "-CFLAGS", "-DTEST_RVE=" + args.rve,
                    str(build / "RiscvCore.sv"), str(root / "tests" / "core.cpp")], cwd=root, check=True)
    subprocess.run([str(build / "obj" / "VRiscvCore")], cwd=root, check=True)


if __name__ == "__main__":
    main()
