"""pack 命令门面 —— 打包脚本在 tools/ 根，统一入口待接入。"""

from __future__ import annotations

from pathlib import Path

from ..output import get_logger

PHASE = 4
HINT = "tools/pack-*.sh / pack-windows.ps1（后续期统一）"

log = get_logger("pack")


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc pack`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
