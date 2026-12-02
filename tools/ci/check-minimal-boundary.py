#!/usr/bin/env python3
"""兼容入口：最小工作台边界守卫已并入架构契约。

规则表与执行逻辑的唯一真源是 `architecture_contract.py` /
`check-architecture-contract.py`；本文件只保留历史命令，避免旧脚本引用失效。
preflight 不会再重复跑两份规则，新的 `check-architecture-contract.py` 已覆盖：
  - contrib 不反向 include 外壳；
  - minimal 不认识 contrib/toolbox/plugin；
  - 旧装配契约不回流。
"""

from __future__ import annotations

import runpy
import sys
from pathlib import Path

STAGES = ()


def main() -> int:
    target = Path(__file__).with_name("check-architecture-contract.py")
    runpy.run_path(str(target), run_name="__main__")
    return 0


if __name__ == "__main__":
    sys.exit(main())
