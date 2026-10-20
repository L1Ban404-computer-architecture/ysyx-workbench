#!/usr/bin/env python3
"""Verify the direct core module ports and packed public ABI against riscv-core."""
import argparse
from pathlib import Path
import re
import subprocess


def public_ports(source):
    source = re.sub(r"//[^\n]*|/\*.*?\*/", "", source, flags=re.S)
    source = re.sub(r"^\s*`[^\n]*", "", source, flags=re.M)
    header = re.search(r"\bmodule\s+riscv_core_impl\b.*?\((.*?)\);", source, re.S).group(1)
    result = []
    kind = None
    for port in header.split(","):
        words = port.split()
        if len(words) > 1:
            kind = tuple(word.split("::")[-1] for word in words[:-1])
        result.append((words[-1], kind))
    return result


def run(command, root, logfile):
    completed = subprocess.run(command, cwd=root, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    logfile.write_text(completed.stdout)
    if completed.returncode:
        raise RuntimeError(f"{command[0]} failed; see {logfile}\n{completed.stdout}")
    return completed.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rve", choices=("0", "1"), required=True)
    parser.add_argument("--generated", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    original = root.parent / "riscv-core" / "rtl"
    generated, build = args.generated.resolve(), args.build.resolve()
    build.mkdir(parents=True, exist_ok=True)
    before = public_ports((original / "core" / "riscv_core_impl.sv").read_text())
    after = public_ports((generated / "riscv_core_impl.sv").read_text())
    if before != after:
        raise AssertionError(f"Public ports differ:\noriginal={before}\nChisel={after}")
    for synthesis in (False, True):
        name = "synthesis" if synthesis else "debug"
        run(["verilator", "--lint-only", "--top-module", "core_abi_consumer",
             *(["-DSYNTHESIS"] if synthesis else []), str(generated / "CoreABI.sv"),
             str(generated / "RiscvSystem.sv"), str(generated / "riscv_core_impl.sv"),
             str(root / "tests" / "core_abi_consumer.sv")], root, build / (name + "-lint.log"))
        print(f"PASS direct CoreBus consumer lint ({name})")
    declarations = {
        "original": [original / "bus" / "riscv_bus_pkg.sv", original / "bus" / "riscv_bus_if.sv",
                     original / "core" / "riscv_core_pkg.sv", original / "core" / "debug" / "riscv_debug_pkg.sv"],
        "chisel": [generated / "CoreABI.sv"],
    }
    layouts = {}
    for name, sources in declarations.items():
        obj = build / name
        run(["verilator", "--binary", "--build", "-j", "2", "--top-module", "abi_probe",
             "-DRISCV_CORE_RVE=" + args.rve, "--Mdir", str(obj), *map(str, sources),
             str(root / "tests" / "abi_modports.sv"), str(root / "tests" / "abi_probe.sv")],
            root, build / (name + "-build.log"))
        output = run([str(obj / "Vabi_probe")], root, build / (name + "-layout.log"))
        layouts[name] = [line for line in output.splitlines() if line.startswith("ABI ")]
    if layouts["original"] != layouts["chisel"]:
        raise AssertionError(f"Packed layouts differ; see {build}/original-layout.log and chisel-layout.log")
    print("PASS public module ports, CoreBus parameters, enum encodings and packed debug layouts")


if __name__ == "__main__":
    main()
