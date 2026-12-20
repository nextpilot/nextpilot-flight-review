"""runtime —— 工具链解析、环境推导、子进程执行与统一输出的共用底座。

三个域（psc / ci / build）都依赖这一层，彼此不互相 import：
- ``env``  平台 / deps 根 / python / qt / git / jobs 的解析；``apply()`` 显式写环境
- ``proc`` 子进程执行（日志落盘、超时 124、缺命令 127、失败只看尾部）
- ``log``  分级日志与颜色（CI 自动无色）、运行环境识别
"""

from __future__ import annotations

from .env import (
    apply,
    deps_root,
    ensure,
    find_file,
    find_tool,
    git_dir,
    is_windows,
    jobs,
    platform,
    python,
    qt_dir,
    tmpdir,
)
from .log import Logger, detect_env, get_logger, is_ci, use_color
from .proc import run

__all__ = [
    "Logger",
    "apply",
    "deps_root",
    "detect_env",
    "ensure",
    "find_file",
    "find_tool",
    "get_logger",
    "git_dir",
    "is_ci",
    "is_windows",
    "jobs",
    "platform",
    "python",
    "qt_dir",
    "run",
    "tmpdir",
    "use_color",
]
