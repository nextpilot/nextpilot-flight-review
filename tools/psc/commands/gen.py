"""gen 命令门面 —— 生成脚本在 tools/codegen/，入口协议统一后接入。"""

from __future__ import annotations

import sys
from pathlib import Path

PHASE = 3
HINT = "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py"


def run(argv: list[str], repo_root: Path) -> int:
    print(
        f"[psc] ``psc gen`` 的统一入口计划在 Phase {PHASE} 迁入；\n      当前可用：{HINT}。",
        file=sys.stderr,
    )
    return 2
