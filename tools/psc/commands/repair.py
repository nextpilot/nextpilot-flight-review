"""修接线：env / 薄壳 / git hooks / 终端入口 —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("repair", argv, repo_root)
