"""build 命令门面 —— 转调 tools/build/ 域（单一真源 configs.py + engine.py）。"""

from __future__ import annotations

import sys
from pathlib import Path


def run(argv: list[str], repo_root: Path) -> int:
    if str(repo_root / "tools") not in sys.path:
        sys.path.insert(0, str(repo_root / "tools"))
    from build.__main__ import main as build_main

    return int(build_main(argv))
