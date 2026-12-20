"""psc 输出层 —— 实现已迁 ``tools/runtime/log.py``，这里只做名字再导出。

psc 内部仍 ``from .output import get_logger``；runtime 是平级底座，psc / ci / build
共用同一套分级日志、颜色决策与运行环境识别。
"""

from __future__ import annotations

from runtime.log import (
    ENV_DEV,
    ENV_GENERIC_CI,
    ENV_GITEE,
    ENV_GITHUB,
    OK_LEVEL,
    Logger,
    detect_env,
    get_logger,
    is_ci,
    use_color,
)

# 兼容旧名（psc 内部与单测沿用 PscLogger）。
PscLogger = Logger

__all__ = [
    "ENV_DEV",
    "ENV_GENERIC_CI",
    "ENV_GITEE",
    "ENV_GITHUB",
    "OK_LEVEL",
    "Logger",
    "PscLogger",
    "detect_env",
    "get_logger",
    "is_ci",
    "use_color",
]
