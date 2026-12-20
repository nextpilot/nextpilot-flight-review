"""版本清单：列版本；--update-hashes 重算 sha256 —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("update", argv, repo_root)
