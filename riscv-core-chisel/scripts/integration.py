#!/usr/bin/env python3
"""Reuse workspace validation without adding dependencies to sibling projects."""

import argparse
import os
from pathlib import Path
import re
import selectors
import signal
import subprocess
import sys
import time


ANSI = re.compile(r"\x1b\[[0-?]*[ -/]*[@-~]")


def rtl_sources(directory):
    sources = sorted(Path(directory).resolve().rglob("*.sv"))
    if not sources:
        raise ValueError(f"no generated SystemVerilog in {directory}")
    # Definitions precede interfaces and modules in the compiler's input order.
    def order(path):
        contents = path.read_text()
        return (0 if re.search(r"^\s*package\s+", contents, re.M) else
                1 if re.search(r"^\s*interface\s+", contents, re.M) else 2, str(path))
    return sorted(sources, key=order)


def write_stable(path, contents):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != contents:
        path.write_text(contents)


def descendants(pid):
    """Only inspect this command's children, so another simulation is untouched."""
    children = Path(f"/proc/{pid}/task/{pid}/children")
    try:
        direct = [int(child) for child in children.read_text().split()]
    except (FileNotFoundError, ProcessLookupError):
        return []
    return direct + [descendant for child in direct for descendant in descendants(child)]


def runner_pid(parent):
    runners = []
    for pid in descendants(parent):
        try:
            if Path(f"/proc/{pid}/exe").resolve().name == "sim-runner":
                runners.append(pid)
        except (FileNotFoundError, ProcessLookupError):
            continue
    if len(runners) != 1:
        return None
    return runners[0]


def interrupt_runner(parent):
    pid = runner_pid(parent)
    if pid is None:
        return False
    try:
        os.kill(pid, signal.SIGINT)
    except ProcessLookupError:
        return False
    return True


def verify_boot_script(path):
    # The completion condition below intentionally describes the current BSP.
    # If the user changes its scripted commands, interactive checking is needed.
    source = re.sub(r"/\*.*?\*/|//[^\n]*", "", Path(path).read_text(), flags=re.S)
    if not re.search(r'static\s+const\s+char\s*\*p\s*=\s*"help\\n"\s*;', source):
        raise ValueError("RT-Thread boot script changed; use make rt-thread and inspect its output")


def run_workload(args):
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not command:
        raise ValueError("missing Make command")
    is_rt = args.mode == "rt-thread"
    if is_rt:
        verify_boot_script(args.uart_source)
    log_path = Path(args.log)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    output = bytearray()
    completion = False
    interrupted = False
    timed_out = False
    started = None
    # Preserve GNU Make's jobserver descriptors. A private session lets us signal
    # the runner while its parent Make processes finish the tracing recipes.
    with log_path.open("wb") as log, subprocess.Popen(
            command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            close_fds=False, start_new_session=True) as process:
        selector = selectors.DefaultSelector()
        selector.register(process.stdout, selectors.EVENT_READ)
        while selector.get_map():
            try:
                events = selector.select(0.2)
                for key, _ in events:
                    chunk = os.read(key.fileobj.fileno(), 65536)
                    if not chunk:
                        selector.unregister(key.fileobj)
                        continue
                    output.extend(chunk)
                    log.write(chunk)
                    log.flush()
                    sys.stdout.buffer.write(chunk)
                    sys.stdout.buffer.flush()
                if is_rt and not interrupted:
                    if started is None and runner_pid(process.pid) is not None:
                        started = time.monotonic()
                    text = ANSI.sub("", output.decode(errors="replace")).replace("\r", "")
                    help_start = text.find("RT-Thread shell commands:")
                    completion = ("Hello RISC-V!" in text and help_start >= 0 and
                                  re.search(r"msh[^\n>]*>", text[help_start:]) is not None)
                    timed_out = started is not None and time.monotonic() - started > args.timeout
                    if completion or timed_out:
                        interrupted = interrupt_runner(process.pid)
                        if interrupted:
                            reason = "boot help completed and shell prompt returned" if completion else "boot timed out"
                            print(f"\nRT-Thread: {reason}; sending SIGINT to this runner.", flush=True)
            except KeyboardInterrupt:
                interrupted = interrupt_runner(process.pid)
                if not interrupted:
                    os.killpg(process.pid, signal.SIGINT)
        status = process.wait()
    text = ANSI.sub("", output.decode(errors="replace")).replace("\r", "")
    print(f"\nValidation log: {log_path}")
    if is_rt:
        # Make translates its child's 130 to 2. INTERRUPTED is expected after
        # deliberate SIGINT; boot output and absence of errors provide evidence.
        valid = (completion and interrupted and not timed_out and
                 "test result: INTERRUPTED" in text and
                 "test result: FAIL" not in text and "difftest mismatch" not in text)
        print("RT-Thread boot/help check: " + ("PASS (stopped after shell prompt)" if valid else "FAIL"))
    else:
        results = re.findall(r"^\[\s*([^\]]+?)\s*\]\s+(PASS|\*\*\*FAIL\*\*\*)\s*$", text, re.M)
        valid = (status == 0 and bool(results) and all(result == "PASS" for _, result in results)
                 and "test result: FAIL" not in text and "test result: PASS" in text)
        print(f"CPU test summary: {'PASS' if valid else 'FAIL'} ({len(results)} test(s))")
    return 0 if valid else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    files = sub.add_parser("filelist")
    files.add_argument("rtl")
    files.add_argument("output")
    contract = sub.add_parser("contract")
    contract.add_argument("path")
    contract.add_argument("rve", choices=("0", "1"))
    formal = sub.add_parser("formal")
    formal.add_argument("rtl")
    formal.add_argument("harness")
    formal.add_argument("output")
    for name in ("cpu-tests", "rt-thread"):
        workload = sub.add_parser(name)
        workload.add_argument("--log", required=True)
        if name == "rt-thread":
            workload.add_argument("--timeout", type=float, default=180)
            workload.add_argument("--uart-source", required=True)
        workload.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    try:
        if args.mode == "filelist":
            sources = rtl_sources(args.rtl)
            includes = sorted({str(source.parent) for source in sources})
            write_stable(args.output, "".join(f"+incdir+{directory}\n" for directory in includes)
                         + "".join(f"{source}\n" for source in sources))
        elif args.mode == "contract":
            config = Path(args.path).read_text()
            actual = "1" if re.search(r"^CONFIG_RVE=y$", config, re.M) else "0"
            if args.rve != actual:
                raise ValueError(f"RVE={args.rve} disagrees with runner contract RVE={actual}; "
                                 "select the ISA in riscv-runner/menuconfig before integration tests")
        elif args.mode == "formal":
            harness = Path(args.harness).resolve()
            original = harness.parents[1]
            # Only reuse ABI declarations and the verification workload. The DUT
            # is the separately elaborated 8-byte-line Chisel specialization.
            sources = [original / "rtl/bus/riscv_bus_pkg.sv",
                       original / "rtl/icache/icache_pkg.sv",
                       original / "rtl/bus/riscv_bus_if.sv",
                       Path(args.rtl).resolve() / "ChiselICacheFormal.sv",
                       Path(__file__).resolve().parents[1] / "tests/icache_formal.sv"]
            sources += sorted(harness.glob("fv_*.sv"))
            for source in sources:
                if not source.is_file():
                    raise ValueError(f"missing formal input {source}; run make generate")
            template = (harness / "icache_fetch.sby").read_text()
            source_list = " ".join(source.name for source in sources)
            write_stable(args.output, template + "\n[script]\nplugin -i slang\n"
                         f"read_slang --no-synthesis-define --single-unit --top fv_icache_fetch {source_list}\n"
                         "prep -top fv_icache_fetch\n\n[files]\n"
                         + "".join(f"{source.name} {source}\n" for source in sources))
        else:
            return run_workload(args)
    except (OSError, ValueError) as error:
        print(f"integration: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
