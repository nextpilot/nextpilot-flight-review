"""装工具链组件（不给组件就全量装） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "install"
SUMMARY = "装工具链组件（不给组件就全量装）"
USAGE = "psc install [组件…] [--dry-run] [--only 包…]"
DETAIL = (
    "装工具链到 ~/.ps-deps。组件：cmake / ninja / ccache / python / rust / "
    "qt / msvc / git / actionlint / prettier。\n"
    "不给组件=全量；--dry-run 只列动作不改磁盘。"
)
FLAGS = ("--dry-run", "--only 包…", "--skip-system", "--root", "--qt-dir")


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("install", argv, repo_root, bootstrap=True)
