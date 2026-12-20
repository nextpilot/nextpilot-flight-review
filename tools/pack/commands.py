"""psc 一级命令：打包（本域脚本待统一入口后接入）。"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# tools/ 进 sys.path：命令模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.command import Command  # noqa: E402
from runtime.log import get_logger  # noqa: E402

HINT = "tools/pack/pack-*.sh / tools/pack/pack-windows.ps1（后续期统一）"

log = get_logger("pack")


class Pack(Command):
    """``psc pack``：打包。脚本在本域，统一入口待接入。"""

    name = "pack"
    summary = "打包（linux / deb / appimage / macos / windows）"
    phase = 4

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument(
            "--target",
            choices=("linux", "deb", "appimage", "macos", "windows"),
            default="",
            help="打包目标；不给=当前平台",
        )

    def run(self, argv: list[str], repo_root: Path) -> int:
        log.error(f"``psc pack`` 的统一入口计划在 Phase {self.phase} 迁入；当前可用：{HINT}。")
        return 2
