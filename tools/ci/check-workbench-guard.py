#!/usr/bin/env python3
"""兼容入口：工作台守卫已并入架构契约。

原规则（工作台 include 业务头、业务 id/op、ps_workbench_browser 链接业务包）现在由
`check-architecture-contract.py` 消费 `architecture_contract.py` 的同一份数据。
本文件只保留历史命令，避免旧脚本引用失效。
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
