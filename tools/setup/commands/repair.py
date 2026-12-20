"""修接线：env / 薄壳 / git hooks / 终端入口 —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "repair"
SUMMARY = "修接线：env 文件 / 薄壳 / git hooks / 终端入口"


def build_parser(prog: str = "psc repair") -> argparse.ArgumentParser:
    return verb_parser("repair", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("repair", argv, repo_root)
