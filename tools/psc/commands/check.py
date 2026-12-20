"""门禁命令 —— 转调 tools/ci/preflightcheck.py，用子进程隔离 sys.argv / ROOT。"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def run(argv: list[str], repo_root: Path) -> int:
    script = repo_root / "tools" / "ci" / "preflightcheck.py"
    return subprocess.call([sys.executable, str(script), *argv], cwd=str(repo_root))
