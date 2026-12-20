"""psc 一级命令门面：每个一级命令一个模块（见蓝图拆包结构）。

每个模块导出 ``run(argv, repo_root) -> int``。实现按分类各归其目录：
setup 域转调 tools/setup/setup.py、check 转调 tools/ci/preflightcheck.py、
build 转调 tools/build/、gen/pack 给提示指路。setup.py 内核不动。
"""

from __future__ import annotations

from . import (
    build,
    check,
    doctor,
    gen,
    install,
    pack,
    prepare,
    repair,
    uninstall,
    update,
)

__all__ = [
    "build",
    "check",
    "doctor",
    "gen",
    "install",
    "pack",
    "prepare",
    "repair",
    "uninstall",
    "update",
]
