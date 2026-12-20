"""pack 命令 —— 打包脚本在本域（tools/pack/），统一入口待接入。"""

from __future__ import annotations

from pathlib import Path

from runtime.log import get_logger

NAME = "pack"
SUMMARY = "打包（linux / deb / appimage / macos / windows）"
USAGE = "psc pack [--target linux|deb|appimage|macos|windows]"
DETAIL = "按目标平台打包；不给 --target 用当前平台。脚本在 tools/pack/，统一入口待接入。"
FLAGS = ("--target …",)
PHASE = 4

HINT = "tools/pack/pack-*.sh / tools/pack/pack-windows.ps1（后续期统一）"

log = get_logger("pack")


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc pack`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
