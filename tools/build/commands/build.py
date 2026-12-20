"""build 命令 —— 本域的编译入口（单一真源 configs.py + engine.py）。"""

from __future__ import annotations

import argparse
from pathlib import Path

NAME = "build"
SUMMARY = "本地统一编译入口（release / debug / clang / asan / workbench）"


def build_parser(prog: str = "psc build") -> argparse.ArgumentParser:
    """参数借本域 __main__ 的那一份（--config / --list / --no-tests / --root）。"""
    from ..__main__ import build_parser as build_parser_

    return build_parser_(prog)


def run(argv: list[str], repo_root: Path) -> int:
    from ..__main__ import main as build_main

    return int(build_main(argv))
