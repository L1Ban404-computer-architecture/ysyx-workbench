#!/usr/bin/env python3
"""将考核子模块的线性提交序列逐笔导出为 git am 补丁。"""

import argparse
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("submodule", choices=("rt-thread-am", "ysyxSoC"))
    parser.add_argument("revision", help="导出到此提交，基线取主仓库记录的子模块指针")
    parser.add_argument("--repo", type=Path, help="保存补丁提交的检出目录")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    repo = args.repo or root / args.submodule
    base = subprocess.check_output(
        ["git", "-C", root, "rev-parse", f"HEAD:{args.submodule}"], text=True
    ).strip()
    git = ["git", "-C", repo]
    tip = subprocess.check_output(
        [*git, "rev-parse", "--verify", "--end-of-options", f"{args.revision}^{{commit}}"],
        text=True,
    ).strip()
    revisions = f"{base}..{tip}"
    if subprocess.run([*git, "merge-base", "--is-ancestor", base, tip]).returncode:
        parser.error(f"{tip} must descend from {base}")
    if base == tip or subprocess.check_output([*git, "rev-list", "--merges", revisions]):
        parser.error("export requires a nonempty linear series")
    commit_count = int(subprocess.check_output([*git, "rev-list", "--count", revisions]))

    output = root / "patch" / args.submodule
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as temporary:
        # 先生成并校验整组邮件，再替换旧文件。CI 按文件名顺序执行 git am。
        subprocess.run(
            [*git, "format-patch", "--numbered", "--no-cover-letter", "--no-stat",
             "--no-signature", "-o", temporary, revisions],
            check=True, stdout=subprocess.DEVNULL,
        )
        patches = sorted(Path(temporary).glob("*.patch"))
        if len(patches) != commit_count:
            parser.error("each commit must produce one patch")
        other_patches = (p for p in output.parent.glob("*/*.patch") if p.parent != output)
        total = sum(p.stat().st_size for p in patches)
        total += sum(p.stat().st_size for p in other_patches)
        if total > 1024 * 1024:
            parser.error("combined patches exceed the CI 1 MiB limit")

        new_names = {p.name for p in patches}
        for patch in patches:
            patch.replace(output / patch.name)
        for obsolete in output.glob("*.patch"):
            if obsolete.name not in new_names:
                obsolete.unlink()
    print(f"{args.submodule}: {len(patches)} patches")


if __name__ == "__main__":
    main()
