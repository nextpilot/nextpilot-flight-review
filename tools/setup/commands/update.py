"""版本清单：列版本；--update-hashes 重算 sha256 —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "update"
SUMMARY = "版本清单：列版本；--update-hashes 重算 sha256"
USAGE = "psc update [组件…] [--json] [--update-hashes] [--write]"
DETAIL = "读 toolchain.json 列版本；--update-hashes 重算产物 sha256，--write 回写。"
FLAGS = ("--json", "--update-hashes", "--write")


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("update", argv, repo_root)
