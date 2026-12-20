"""门禁命令 —— 转调 ci 域入口，与 ``python -m ci`` 是同一份实现。"""

from __future__ import annotations

import sys
from pathlib import Path


def run(argv: list[str], repo_root: Path) -> int:
    tools = repo_root / "tools"
    if str(tools) not in sys.path:
        sys.path.insert(0, str(tools))
    from ci.preflightcheck import run as ci_run

    return int(ci_run(argv))
