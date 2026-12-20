"""configure 一次算完（内部命令，不列 --help） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "prepare"
SUMMARY = "configure 一次算完（内部接口，configure 门禁调用）"
USAGE = "psc prepare [--cc CC] [--out DIR] [--no-install]"
DETAIL = "CMake configure 时自动调用的门禁；手工也能跑。"
FLAGS = ("--cc", "--out", "--no-install")
HIDDEN = True


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("prepare", argv, repo_root)
