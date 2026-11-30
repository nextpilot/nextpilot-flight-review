#!/usr/bin/env python3
"""工作台守卫：扫描 src/minimal/workbench/browser 的业务依赖回流。"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

from check_runtime import add_common_args, context

STAGES = ("push", "ci")

ROOT = Path(__file__).resolve().parents[2]
SHELL_DIR = ROOT / "src/minimal/workbench/browser"
FAIL = 0
BIZ_HEAD = re.compile(r"^(Plot|Data|Script|Protocol|Report|Analysis|Automotive|Workspace)")
BIZ_ID = re.compile(r'"(data|plot|script|protocol|report|analysis|automotive|workspace|settings|mod)\.[a-zA-Z]')
BIZ_OP = re.compile(
    r'QStringLiteral\("(data|plot|script|protocol|report|analysis|automotive|workspace|settings)\.'
    r'[a-zA-Z.]*"\)'
)
COMMENT = re.compile(r"^\s*(//|\*|#)")


def fail(message: str) -> None:
    global FAIL
    print(f"FAIL: {message}")
    FAIL = 1


def files(pattern: str) -> list[Path]:
    return sorted(SHELL_DIR.rglob(pattern))


def main() -> int:
    global ROOT, SHELL_DIR
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ROOT = context(args).root
    SHELL_DIR = ROOT / "src/minimal/workbench/browser"

    print("=== 工作台守卫 ===")
    if not (SHELL_DIR / "parts").is_dir():
        fail(f"工作台 parts 目录不存在（{SHELL_DIR / 'parts'}）——判据无从执行")
        print("=== 工作台守卫失败 ===")
        return 1

    includes: list[str] = []
    for path in sorted(SHELL_DIR.rglob("*")):
        if not path.is_file():
            continue
        for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
            match = re.search(r'#include "([^"]+)"', line)
            if match and BIZ_HEAD.search(match.group(1)):
                includes.append(f"{path.relative_to(ROOT)}: {match.group(1)}")
    if includes:
        fail("工作台 include 了业务头：" + " ".join(includes))
    else:
        print("  [ok] 工作台不 include 业务头")

    ids: list[str] = []
    for path in [*files("*.cpp"), *files("*.h")]:
        for lineno, line in enumerate(path.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
            if COMMENT.match(line):
                continue
            if BIZ_ID.search(line):
                ids.append(f"{path.relative_to(ROOT)}:{lineno}: {line.strip()}")
    if ids:
        fail("工作台出现业务模块 id：")
        print("\n".join(ids[:10]))
    else:
        print("  [ok] 工作台零业务模块 id")

    cmake = SHELL_DIR / "CMakeLists.txt"
    links: list[str] = []
    if cmake.is_file():
        for lineno, line in enumerate(cmake.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
            if COMMENT.match(line):
                continue
            if re.search(r"ps_module_|ps_toolbox_|ps_parser_|ps_assembly|ps_app", line):
                links.append(f"{cmake.relative_to(ROOT)}:{lineno}: {line.strip()}")
    if links:
        fail("ps_gui 链接了业务 target：" + " ".join(links))
    else:
        print("  [ok] ps_gui 链接清单零业务 target")

    ops: list[str] = []
    for path in [*files("*.cpp"), *files("*.h")]:
        for lineno, line in enumerate(path.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
            if re.match(r"\s*(//|\*)", line):
                continue
            if BIZ_OP.search(line):
                ops.append(f"{path.relative_to(ROOT)}:{lineno}: {line.strip()}")
    if ops:
        fail("工作台重新出现业务 op 分派：")
        print("\n".join(ops[:10]))
    else:
        print("  [ok] 工作台无业务 op 分派表")

    if FAIL:
        print("=== 工作台守卫未通过 ===")
        return 1
    print("=== 工作台守卫通过 ===")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
