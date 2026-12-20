"""修接线：env / 薄壳 / git hooks / 终端入口 —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "repair"
SUMMARY = "修接线：env 文件 / 薄壳 / git hooks / 终端入口"
USAGE = "psc repair [--check]"
DETAIL = "重新挂载 env / 薄壳 / hooks / 入口；--check 只比对薄壳不改盘。"
FLAGS = ("--check", "--root")


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("repair", argv, repo_root)
