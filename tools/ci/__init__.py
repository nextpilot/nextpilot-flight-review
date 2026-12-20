"""ci —— 门禁域：检查器（check-*.py）、注册表与调度。

调度器两种调用同一份实现：脚本方式 ``python tools/ci/preflightcheck.py``
（git hook 经 preflightcheck.sh 走这条）、包方式 ``python -m ci``（psc check 走这条）。
"""

from __future__ import annotations
