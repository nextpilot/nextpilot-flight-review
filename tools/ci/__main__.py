"""``python -m ci`` 入口：psc check 走这条，与脚本方式共用 preflightcheck.run。"""

from __future__ import annotations

import sys

from .preflightcheck import run

if __name__ == "__main__":
    sys.exit(run())
