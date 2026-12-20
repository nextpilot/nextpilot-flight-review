#!/usr/bin/env python3
"""整文件批量重排告警：改动行数远大于忽略空白后的行数时失败。"""

from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,  # noqa: E402
    Result,
    get_diff_tokens,
    make_failed,
    make_passed,
    make_skipped,
    matches,
)
from runtime.git import git  # noqa: E402


class BulkReformat(CheckerBase):
    """按 diff 选面看「改动行 vs 忽略空白的改动行」，抓整文件重排。"""

    name = "bulk-reformat"
    category = "guard"
    description = "整文件批量重排告警：改动行数远大于去空白后行数时失败"
    stages = ("commit", "push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        if os.environ.get("ALLOW_REFORMAT") == "1":
            return make_passed("ALLOW_REFORMAT=1，跳过整文件重排告警")

        if not ctx.scope.is_diff:
            # 整文件重排是 diff 形态的判据（看改动行 vs 忽略空白的改动行），
            # 其余选面没有 hunk 语义，说清楚跳过，不假装查过。
            return make_skipped(f"整文件重排告警只对 diff 选面成立，当前是 {ctx.scope.raw or ctx.scope.kind}")

        diff = ["diff", *get_diff_tokens(ctx)]
        allow = set()
        allowlist = ctx.root / "tools/ci/bulk-reformat-allowlist.txt"
        if allowlist.is_file():
            allow = {line.strip() for line in allowlist.read_text(encoding="utf-8").splitlines() if line.strip()}

        added: dict[str, int] = {}
        for line in git(ctx.root, *diff, "--numstat", "--", "*.cpp", "*.h", "*.hpp").stdout.splitlines():
            parts = line.split("\t", 2)
            if len(parts) == 3:
                added[parts[2]] = int(parts[0]) if parts[0].isdigit() else 0
        white: dict[str, int] = {}
        for line in git(ctx.root, *diff, "-w", "--numstat", "--", "*.cpp", "*.h", "*.hpp").stdout.splitlines():
            parts = line.split("\t", 2)
            if len(parts) == 3:
                white[parts[2]] = int(parts[0]) if parts[0].isdigit() else 0

        reorder: list[str] = []
        for path, value in added.items():
            if not matches(path, ctx) or path in allow:
                continue
            if value > 200 and value > 3 * (white.get(path, 0) + 1):
                print(f"[FAIL] {path}：改动行 {value} vs 忽略空白 {white.get(path, 0)} —— 疑似整文件重排")
                reorder.append(path)
        if reorder:
            return make_failed(f"{len(reorder)} 个文件疑似整文件重排")
        return make_passed("无整文件重排")


if __name__ == "__main__":
    raise SystemExit(BulkReformat().main())
