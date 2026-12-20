"""``python3 -m psc`` 入口：CI 与仓库内开发直调，不依赖安装 psc。"""

from __future__ import annotations

import sys

from .cli import main

if __name__ == "__main__":
    sys.exit(main())
