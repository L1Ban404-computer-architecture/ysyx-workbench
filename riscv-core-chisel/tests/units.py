#!/usr/bin/env python3
"""Elaborate and compare Chisel instruction units with the original SystemVerilog."""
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
    original = root.parent / "riscv-core" / "rtl" / "core"
    build = args.build.resolve()
    build.mkdir(parents=True, exist_ok=True)
    subprocess.run(shlex.split(args.mill) + ["--no-server", "core.runMain", "riscv.UnitGenerate",
                   str(build), args.rve], cwd=root, check=True)
    sources = [original / "riscv_core_pkg.sv", original / "riscv_core_if.sv"]
    sources += [original / "units" / (name + ".sv")
                for name in ("decoder", "imm_gen", "alu", "branch_unit")]
    sources += [original / "state" / "csr_unit.sv", build / "UnitHarness.sv",
                root / "tests" / "unit_compare.sv"]
    subprocess.run(["verilator", "--cc", "--exe", "--build", "-j", "2",
                    "--top-module", "unit_compare", "-Wno-fatal", "-Wno-WIDTHEXPAND",
                    "-Wno-WIDTHTRUNC", "-Wno-TIMESCALEMOD", "-DRISCV_CORE_RVE=" + args.rve,
                    "--Mdir", str(build / "obj"), *map(str, sources),
                    str(root / "tests" / "unit_compare.cpp")], cwd=root, check=True)
    subprocess.run([str(build / "obj" / "Vunit_compare")], cwd=root, check=True)


if __name__ == "__main__":
    main()
