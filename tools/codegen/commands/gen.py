"""gen 命令 —— 生成脚本在本域（tools/codegen/），统一入口待脚本协议一致后接入。"""

from __future__ import annotations

import argparse
from pathlib import Path

from runtime.log import get_logger

NAME = "gen"
SUMMARY = "代码生成（seed-flights / metadata 等）"
PHASE = 3

HINT = "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py"

log = get_logger("gen")


def build_parser(prog: str = "psc gen") -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog=prog)
    parser.add_argument("target", nargs="?", metavar="目标", help="生成目标；统一入口待接入")
    parser.add_argument("--kind", default="", help="生成类型（按目标解释）")
    return parser


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc gen`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
