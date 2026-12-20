"""``python -m ci`` 入口：与脚本方式共用 preflightcheck 的实现。"""

from __future__ import annotations

import sys

from .preflightcheck import execute

if __name__ == "__main__":
    sys.exit(execute())
