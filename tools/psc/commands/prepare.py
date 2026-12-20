"""configure 一次算完（内部命令，不列 --help） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("prepare", argv, repo_root)
