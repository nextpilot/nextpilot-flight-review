"""工具链体检（原 setup.py check；check 留给门禁） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("check", argv, repo_root)
