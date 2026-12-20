"""pack 命令门面 —— 打包脚本在 tools/ 根，统一入口待接入。"""

from __future__ import annotations

import sys
from pathlib import Path

PHASE = 4
HINT = "tools/pack-*.sh / pack-windows.ps1（后续期统一）"


def run(argv: list[str], repo_root: Path) -> int:
    print(
        f"[psc] ``psc pack`` 的统一入口计划在 Phase {PHASE} 迁入；\n      当前可用：{HINT}。",
        file=sys.stderr,
    )
    return 2
