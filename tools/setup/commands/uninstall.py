"""卸受管组件（all=全部） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "uninstall"
SUMMARY = "卸受管组件（all=全部）"
USAGE = "psc uninstall <组件|all> [--dry-run] [--force]"
DETAIL = "卸 ~/.ps-deps 里的受管组件；不动系统工具与 env 挂载。"
FLAGS = ("--dry-run", "--force", "--root")


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("uninstall", argv, repo_root)
