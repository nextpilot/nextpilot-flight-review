"""装工具链组件（不给组件就全量装） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("install", argv, repo_root, bootstrap=True)
