"""gen 命令门面 —— 生成脚本在 tools/codegen/，入口协议统一后接入。"""

from __future__ import annotations

from pathlib import Path

from ..output import get_logger

PHASE = 3
HINT = "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py"

log = get_logger("gen")


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc gen`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
