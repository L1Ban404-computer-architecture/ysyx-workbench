#!/usr/bin/env python3
"""Exercise bus handshakes and BTB replacement against independent host models."""
import argparse
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rtl", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--verilator", default="verilator")
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    for name, top in (("bus", "MemAxi"), ("btb", "BranchPredictor")):
        output = args.build.resolve() / name
        output.mkdir(parents=True, exist_ok=True)
        subprocess.run([
            args.verilator, "--cc", "--exe", "--build", "-j", "2", "--assert",
            "--Mdir", str(output), "--prefix", "V" + name, "--top-module", top,
            "-CFLAGS", "-std=c++20", str(args.rtl.resolve()),
            str(here / (name + "_test.cpp")),
        ], check=True)
        subprocess.run([str(output / ("V" + name))], check=True)


if __name__ == "__main__":
    main()
