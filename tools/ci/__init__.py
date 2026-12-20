"""ci —— 门禁域：检查器（check-*.py）、注册表与调度。

调度器两种调用同一份实现：脚本方式 ``python tools/ci/preflightcheck.py``、
包方式 ``python -m ci``。git hook 与 CI 都经 ``tools/psc/psc check`` 进来，不直调。"""

from __future__ import annotations
