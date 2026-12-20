"""卸受管组件（all=全部） —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "uninstall"
SUMMARY = "卸受管组件（all=全部）"


def build_parser(prog: str = "psc uninstall") -> argparse.ArgumentParser:
    return verb_parser("uninstall", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("uninstall", argv, repo_root)
