#!/usr/bin/env python3
"""Export git-am mailboxes from the two working trees without creating commits."""
import os
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
bases = {
    "rt-thread-am": "72ba231bb79db53f1c07920f2642ef20679faeff",
    "ysyxSoC": "bcdcbc3e8d97a11c07d3007e14f33c6147c02a8e",
}
total = 0
for name, base in bases.items():
    directory = root / name
    with tempfile.TemporaryDirectory() as temporary:
        env = os.environ.copy()
        env["GIT_INDEX_FILE"] = str(pathlib.Path(temporary) / "index")

        def git(*args):
            return subprocess.check_output(["git", *args], cwd=directory, env=env)

        git("read-tree", base)
        git("add", "-A", "--", ".")
        diff = git("diff", "--cached", "--binary", "--full-index", base)
    if not diff:
        raise SystemExit(f"{name}: no patch relative to {base}")
    header = ("From " + "0" * 40 + " Mon Sep 17 00:00:00 2001\n"
              "From: Li Bohan <ysyx_25080230@ysyx.org>\n"
              "Date: Sun, 15 Nov 2026 12:00:00 +0800\n"
              f"Subject: [PATCH] {name}: integrate runner assessment platform\n\n"
              f"Upstream base: {base}\n\n---\n")
    output = root / "patch" / name
    output.mkdir(parents=True, exist_ok=True)
    path = output / "0001-runner-assessment.patch"
    content = header.encode() + diff + b"-- \n2.43.0\n"
    path.write_bytes(content)
    total += len(content)
    print(f"{path.relative_to(root)}: {len(content)} bytes")
if total >= 1024 * 1024:
    raise SystemExit("combined patches exceed the CI 1 MiB limit")
