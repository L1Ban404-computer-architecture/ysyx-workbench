#!/usr/bin/env python3
"""Exercise the same shell commands as CI, then interrupt only this runner."""
import argparse
import os
from pathlib import Path
import selectors
import signal
import subprocess
import time

parser = argparse.ArgumentParser()
parser.add_argument("--platform", choices=["core", "soc"], default="soc")
parser.add_argument("--dut", choices=["nemu", "npc", "ysyxsoc"], default="ysyxsoc")
parser.add_argument("--ref", default="")
parser.add_argument("--timeout", type=int, default=600)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
log = root / "build/validation" / f"rtt-{args.platform}-{args.dut}-commands.log"
log.parent.mkdir(parents=True, exist_ok=True)
command = ["make", "-f", str(root / "abstract-machine/run.mk"),
           "APP=" + str(root / "rt-thread-am/bsp/abstract-machine"),
           "ISA=riscv32e", f"PLATFORM={args.platform}",
           f"DUT={args.dut}", f"REF={args.ref}", "run"]
env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
proc = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT, env=env)
selector = selectors.DefaultSelector()
selector.register(proc.stdout, selectors.EVENT_READ)
steps = [(b"help\n", b"am_hello"), (b"am_hello\n", b"Hello, AbstractMachine!"),
         (b"am_microbench\n", b"MicroBench PASS"),
         (b'echo "RTTCHECK"\n', b"\nRTTCHECK")]
pending = b""
buffer = b""
completed = False

def interrupt_runner():
  parents = {proc.pid}
  rows = {}
  for entry in Path("/proc").iterdir():
    if not entry.name.isdigit():
      continue
    try:
      status = (entry / "stat").read_text().split(")", 1)[1].split()
      rows[int(entry.name)] = (int(status[1]), (entry / "cmdline").read_bytes())
    except (OSError, ValueError):
      pass
  for _ in range(10):
    parents.update(pid for pid, (parent, _) in rows.items() if parent in parents)
  for pid in parents - {proc.pid}:
    if "sim-runner" in rows.get(pid, (0, b""))[1].split(b"\0")[0].decode(errors="replace"):
      try:
        os.kill(pid, signal.SIGINT)
      except ProcessLookupError:
        pass

try:
  deadline = time.monotonic() + args.timeout
  with log.open("wb") as output:
    while time.monotonic() < deadline:
      for key, _ in selector.select(0.25):
        chunk = os.read(key.fd, 65536)
        if not chunk:
          raise RuntimeError("simulation exited before completing the command sequence")
        output.write(chunk)
        output.flush()
        buffer += chunk
        matched = buffer.find(pending)
        if matched >= 0 and b"msh />" in buffer[matched + len(pending):]:
          if not steps:
            completed = True
            break
          command, pending = steps.pop(0)
          proc.stdin.write(command)
          proc.stdin.flush()
          print(f"sent {command.decode().strip()}", flush=True)
          buffer = b""
      if completed:
        break
    if not completed:
      raise RuntimeError(f"RT-Thread command sequence timed out after {args.timeout}s")
finally:
  interrupt_runner()
  try:
    remainder, _ = proc.communicate(timeout=30)
    with log.open("ab") as output:
      output.write(remainder)
  except subprocess.TimeoutExpired:
    proc.kill()
    proc.wait()
if completed:
  print(f"PASS: commands completed; SIGINT ended the waiting shell. Log: {log}")
