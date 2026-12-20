"""门禁命令 —— 本域的阶段门禁入口，与 ``python -m ci`` 是同一份实现。"""

from __future__ import annotations

import argparse
from pathlib import Path

NAME = "check"
SUMMARY = "门禁：按阶段跑静态守卫 / 格式 / 构建检查"


def build_parser(prog: str = "psc check") -> argparse.ArgumentParser:
    """参数借本域 preflightcheck 的那一份（--stage / --scope / --only / 透传）。"""
    from ..preflightcheck import build_parser as ci_parser

    return ci_parser(prog)


def run(argv: list[str], repo_root: Path) -> int:
    from ..preflightcheck import run as ci_run

    return int(ci_run(argv))
