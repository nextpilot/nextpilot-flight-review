"""工具链体检（原 setup.py check；check 留给门禁） —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "doctor"
SUMMARY = "工具链体检：实测 / 要求 / 来源 / 落点 / 修法"


def build_parser(prog: str = "psc doctor") -> argparse.ArgumentParser:
    return verb_parser("check", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("check", argv, repo_root)
