"""runtime —— 各域共用的底座，彼此不互相 import。

四个域（psc / ci / build / setup）都依赖这一层：
- ``env``       平台策略、路径布局、deps 根 / python / jobs 的解析与施加
- ``git``       仓库 git 调用与可执行文件定位（``PS_GIT`` → ``find_command`` → 注册表目录）
- ``toolchain`` 工具链清单（toolchain.json）、下载、解包、组件契约（ToolBase / ToolRegistry）
- ``proc``      子进程执行（日志落盘、超时 124、缺命令 127、失败只看尾部）
- ``log``       分级日志与颜色（CI 自动无色）、运行环境识别
- ``command`` / ``checker``  一级命令与检查器的模板类（继承即注册）
"""

from __future__ import annotations

from .env import (
    apply_env,
    ensure_env,
    find_file,
    find_tool,
    get_deps_root,
    get_jobs,
    get_platform,
    get_python,
    get_tmpdir,
    is_windows,
)
from .log import Logger, detect_env, get_logger, is_ci, is_color_enabled
from .proc import run

__all__ = [
    "Logger",
    "apply_env",
    "get_deps_root",
    "detect_env",
    "ensure_env",
    "find_file",
    "find_tool",
    "get_logger",
    "is_ci",
    "is_windows",
    "get_jobs",
    "get_platform",
    "get_python",
    "run",
    "get_tmpdir",
    "is_color_enabled",
]
