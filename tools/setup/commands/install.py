"""装工具链组件（不给组件就全量装） —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "install"
SUMMARY = "装工具链组件（不给组件就全量装）"


def build_parser(prog: str = "psc install") -> argparse.ArgumentParser:
    return verb_parser("install", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("install", argv, repo_root, bootstrap=True)
