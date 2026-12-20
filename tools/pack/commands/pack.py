"""pack 命令 —— 打包脚本在本域（tools/pack/），统一入口待接入。"""

from __future__ import annotations

import argparse
from pathlib import Path

from runtime.log import get_logger

NAME = "pack"
SUMMARY = "打包（linux / deb / appimage / macos / windows）"
PHASE = 4

HINT = "tools/pack/pack-*.sh / tools/pack/pack-windows.ps1（后续期统一）"

log = get_logger("pack")


def build_parser(prog: str = "psc pack") -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog=prog)
    parser.add_argument(
        "--target",
        choices=("linux", "deb", "appimage", "macos", "windows"),
        default="",
        help="打包目标；不给=当前平台",
    )
    return parser


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc pack`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
