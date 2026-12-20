"""版本清单：列版本；--update-hashes 重算 sha256 —— psc 一级命令，转调本域 setup.py。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .common import run_setup, verb_parser

NAME = "update"
SUMMARY = "版本清单：列版本；--update-hashes 重算 sha256"


def build_parser(prog: str = "psc update") -> argparse.ArgumentParser:
    return verb_parser("update", prog)


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("update", argv, repo_root)
