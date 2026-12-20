"""ci —— 门禁域：只有检查器（``check-*.py``）。

每个检查器继承 ``runtime.checker.CheckerBase``，一个文件就是一个 ``psc check-<短名>``
一级命令；按阶段挑选、跑、汇总的调度器在 ``runtime/checker/preflight.py``，
``psc check`` 落到那里。本域不做调度，也不认识 psc。
"""

from __future__ import annotations
