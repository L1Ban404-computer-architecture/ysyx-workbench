#!/usr/bin/env python3
"""Check cache data, cancellation, refill errors and replacement across geometries."""
import argparse
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--mill", default="mill")
    parser.add_argument("--verilator", default="verilator")
    args = parser.parse_args()
    source = Path(__file__).resolve().with_name("cache_test.cpp")
    matrix = ((16, 4, 2, "round-robin", 1), (8, 4, 2, "round-robin", 1),
              (4, 1, 1, "fixed", 0), (16, 2, 4, "tree-plru", 2))
    for block, sets, ways, policy, policy_id in matrix:
        output = args.build.resolve() / f"b{block}-s{sets}-w{ways}-{policy}"
        output.mkdir(parents=True, exist_ok=True)
        rtl = output / "CacheTest.sv"
        subprocess.run([args.mill, "--no-server", "core.runMain", "riscv.CacheGenerate",
                        str(rtl), str(block), str(sets), str(ways), policy], check=True)
        subprocess.run([
            args.verilator, "--cc", "--exe", "--build", "-j", "2", "--assert",
            "--Mdir", str(output / "obj"), "--prefix", "Vcache", "--top-module", "CacheTest",
            "-CFLAGS", f"-std=c++20 -DBLOCK_BYTES={block} -DSET_COUNT={sets} "
                       f"-DWAY_COUNT={ways} -DPOLICY={policy_id}",
            str(rtl), str(source),
        ], check=True)
        subprocess.run([str(output / "obj" / "Vcache")], check=True)


if __name__ == "__main__":
    main()
