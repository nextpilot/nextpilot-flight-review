#!/usr/bin/env python3
"""clang-tidy 增量：配置 compile_commands，逐 .cpp 跑，再按新增行做门禁。

两种模式：
    tools/ci/check-clang-tidy.py --scope branch:origin/main
        检查器模式：配置、执行 clang-tidy，并生成日志后判定。
    tools/ci/check-clang-tidy.py --log tidy.log --scope branch:origin/main
        纯门禁模式：只解析已有日志，不配置、不执行 clang-tidy。

退出码：0 = 通过；1 = 新增行有 finding；2 = 门禁未运行（无改动 / 基线缺失 / diff 失败）。
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

from check_runtime import add_common_args, context, git, run, select

STAGES = ("ci",)

HUNK_RE = re.compile(r"^\+\+\+ b/(?P<file>.+)$")
RANGE_RE = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")
WARN_RE = re.compile(r"^(?P<file>.+?):(?P<line>\d+):(?P<col>\d+): (?:warning|error): ")


def added_lines(base: str, root: Path) -> dict[str, set[int]]:
    """返回 {相对路径: 新增行号集合}，只看 .cpp/.cxx（clang-tidy 的 TU 范围）。"""
    out = git(
        root,
        "diff",
        "-U0",
        "--diff-filter=d",
        f"{base}...HEAD",
        "--",
        "*.cpp",
        "*.cxx",
    )
    if out.returncode != 0:
        print(f"[tidy] git diff 失败：{out.stderr.strip()}", file=sys.stderr)
        sys.exit(2)

    result: dict[str, set[int]] = defaultdict(set)
    cur: str | None = None
    for line in out.stdout.splitlines():
        m = HUNK_RE.match(line)
        if m:
            cur = m.group("file")
            continue
        m = RANGE_RE.match(line)
        if m and cur:
            start = int(m.group(1))
            count = int(m.group(2)) if m.group(2) is not None else 1
            result[cur].update(range(start, start + count))
    return dict(result)


def findings(log_path: Path, root: Path) -> list[tuple[str, int, str]]:
    """解析 clang-tidy 输出，把绝对路径归一成仓库相对路径。"""
    items: list[tuple[str, int, str]] = []
    root_text = str(root)
    with log_path.open(encoding="utf-8", errors="replace") as fh:
        for line in fh:
            m = WARN_RE.match(line)
            if not m:
                continue
            path = m.group("file")
            if path.startswith(root_text):
                path = os.path.relpath(path, root_text)
            items.append((path, int(m.group("line")), line.strip()))
    return items


def resolve_base(root: Path) -> str | None:
    """scope 未给基线时的兜底：优先 origin/main，其次 HEAD~1；都不可用返回 None。"""
    for ref in ("origin/main", "HEAD~1"):
        result = git(root, "rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}")
        if result.returncode == 0:
            return ref
    return None


def gate(log_path: Path, ctx, max_findings: int) -> int:
    """只阻断本次变更新增行上的 finding，存量问题不阻断。"""
    base = ctx.base
    if not base:
        base = resolve_base(ctx.root) or ""
        if not base:
            print(
                "[tidy] scope 为空且无可用基线（origin/main / HEAD~1 都不可用）：按阻断处理（fail-closed）",
                file=sys.stderr,
            )
            return 2
        print(f"[tidy] scope 未给基线，回退到 {base}")

    touched = added_lines(base, ctx.root)
    if not touched:
        print("[tidy] 本次没有新增的 C++ 行，跳过")
        return 0

    all_findings = findings(log_path, ctx.root)
    hits = []
    seen: set[tuple[str, int, str]] = set()
    for path, line, raw in all_findings:
        if line in touched.get(path, set()):
            key = (path, line, raw.split("warning: ")[-1])
            if key in seen:
                continue
            seen.add(key)
            hits.append(raw)

    total = len(all_findings)
    if not hits:
        print(f"[tidy] 存量 finding {total} 条，新增行 0 条 → 通过")
        return 0

    print(f"[tidy] 本次新增行上的 clang-tidy finding：{len(hits)} 条（存量 {total} 条不计）")
    for h in hits[:max_findings]:
        print(f"  {h}")
    if len(hits) > max_findings:
        print(f"  ... 其余 {len(hits) - max_findings} 条见 artifact/tidy.log")
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True, description=__doc__)
    add_common_args(parser)
    parser.add_argument("--tmp", type=Path, default=None, help="日志目录，默认 TMPDIR")
    parser.add_argument("--log", type=Path, default=None, help="已有 clang-tidy 日志：只做新增行门禁")
    parser.add_argument("--max", type=int, default=50, help="最多打印多少条 finding")
    args = parser.parse_args()
    ctx = context(args)

    if args.log:
        return gate(args.log.expanduser().resolve(), ctx, args.max)

    tmp = args.tmp.expanduser().resolve() if args.tmp else Path(os.environ.get("TMPDIR") or tempfile.gettempdir())
    tmp.mkdir(parents=True, exist_ok=True)

    files = [item for item in select(ctx, "*.cpp") if not item.startswith("src/3rdparty/")]
    if not files:
        print("无 .cpp 改动，tidy 跳过")
        return 2

    cfg_log = tmp / "ps_tidy_configure.log"
    rc = run(
        [
            "cmake",
            "-S",
            ".",
            "-B",
            str(ctx.work),
            "-G",
            "Ninja",
            "-DPS_BUILD_TESTS=OFF",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
        ],
        root=ctx.root,
        log=cfg_log,
    ).returncode
    if rc:
        print(f"tidy configure 失败：{cfg_log}")
        print(cfg_log.read_text(encoding="utf-8", errors="replace")[-3000:])
        return 1

    log = tmp / "tidy.log"
    log.write_bytes(b"")
    with log.open("ab") as handle:
        for item in files:
            handle.write(f"=== {item} ===\n".encode())
            subprocess.run(
                ["clang-tidy", "-p", str(ctx.work), item],
                cwd=ctx.root,
                stdout=handle,
                stderr=subprocess.STDOUT,
                check=False,
            )
    return gate(log, ctx, args.max)


if __name__ == "__main__":
    sys.exit(main())
