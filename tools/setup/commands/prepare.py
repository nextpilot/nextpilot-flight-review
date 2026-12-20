"""configure 一次算完（内部命令，不列 --help） —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "prepare"
SUMMARY = "configure 一次算完（内部接口，configure 门禁调用）"
HIDDEN = True


def build_parser(prog: str = "psc prepare") -> argparse.ArgumentParser:
    return verb_parser("prepare", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("prepare", argv, repo_root)
