"""psc 一级命令：代码生成（本域脚本待统一协议后接入）。"""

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

HINT = "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py"

log = get_logger("gen")


class Gen(Command):
    """``psc gen``：代码生成。生成脚本在本域，统一入口待接入。"""

    name = "gen"
    summary = "代码生成（seed-flights / metadata 等）"
    phase = 3

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("target", nargs="?", metavar="目标", help="生成目标；统一入口待接入")
        parser.add_argument("--kind", default="", help="生成类型（按目标解释）")

    def run(self, argv: list[str], repo_root: Path) -> int:
        log.error(f"``psc gen`` 的统一入口计划在 Phase {self.phase} 迁入；当前可用：{HINT}。")
        return 2
