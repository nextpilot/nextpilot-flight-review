#!/usr/bin/env python3
"""整文件批量重排告警：改动行数远大于忽略空白后的行数时失败。"""

from __future__ import annotations

import argparse
import os
import sys

from check_runtime import add_common_args, context, diff_args, git, matches

STAGES = ("commit", "push", "ci")


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)

    if os.environ.get("ALLOW_REFORMAT") == "1":
        print("ALLOW_REFORMAT=1，跳过整文件重排告警")
        return 0

    if ctx.scope == "all":
        print("scope=all，整文件重排告警不适用")
        return 0
    diff = diff_args(ctx)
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

    reorder = 0
    for path, value in added.items():
        if not matches(path, ctx) or path in allow:
            continue
        if value > 200 and value > 3 * (white.get(path, 0) + 1):
            print(f"[FAIL] {path}：改动行 {value} vs 忽略空白 {white.get(path, 0)} —— 疑似整文件重排")
            reorder += 1
    if reorder:
        return 1
    print("无整文件重排")
    return 0


if __name__ == "__main__":
    sys.exit(main())
