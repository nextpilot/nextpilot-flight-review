"""仓库里的 git 调用 —— 参数口径与可执行文件定位都只在这里。

要调的 git 命令各家不同，但「怎么调」必须只有一份：``-C <仓库根>`` 由这里统一给，
``core.quotePath=false`` 让中文路径按原样输出（否则拿到 ``\\344\\270\\255`` 这种转义），
解码、退出码、失败归一交给 ``proc.run``。调用方只说子命令与参数。

    git(root, "ls-files", "-z")          拿 CompletedProcess，自己看 stdout / returncode
    git_out(root, "rev-parse", "HEAD")   取 stdout 去空白，失败给空串

git 在哪由 ``exe()`` 一条链决定（``PS_GIT`` → ``which`` → 注册表里组件申报的目录）。
本模块不写任何安装路径：常见落点是 ``GitTool`` 的知识，它扫到后登记进注册表。

不要在域脚本里自己拼 ``["git", "-C", ...]``：路径转义开关少写一处，中文文件名就会
在门禁里变成一串八进制。
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

from . import env, proc


def exe() -> str | None:
    """git 可执行文件：``PS_GIT`` 覆盖 → ``find_command``（PATH + 受管 bin）→ 注册表目录。

    注册表那条是给「装了 git 但当前 shell 的 PATH 里没有」准备的（Windows 常态）：
    目录由 ``psc install`` / ``psc repair`` 让组件扫到后登记，本模块只按名字去目录里找。
    """
    override = os.environ.get("PS_GIT")
    if override and Path(override).is_file():
        return override
    found = env.find_command("git")
    if found:
        return found
    return _from_registry()


def _from_registry() -> str | None:
    """在注册表申报的 PATH 目录里找 git；表读不到或没命中就是 None。"""
    name = f"git{env.PLATFORM.exe_suffix}"
    try:
        from .toolchain.registry import Registry
    except ImportError:
        return None
    try:
        dirs = Registry(env.get_deps_root()).get_path_list()
    except (OSError, RuntimeError, ValueError):
        return None
    for directory in dirs:
        candidate = Path(directory) / name
        if candidate.is_file():
            return str(candidate)
    return None


def git(root: Path | str, *args: str, text: bool = True, check: bool = False) -> proc.CompletedProcess:
    """在 ``root`` 里跑一条 git 子命令。缺 git 时给一次明确修法，再由 ``proc`` 归一成 127。"""
    env.ensure_env()
    found = exe()
    if not found:
        print(
            "缺 git：`psc install git`（或 `psc repair` 让它扫到本机安装），也可设 PS_GIT=<git 可执行文件>",
            file=sys.stderr,
        )
    return proc.run(
        [found or "git", "-C", str(root), "-c", "core.quotePath=false", *args],
        capture_output=True,
        text=text,
        check=check,
    )


def git_out(root: Path | str, *args: str) -> str:
    """跑一条 git 子命令并取 stdout（去首尾空白）；失败就是空串，由调用方判空。"""
    return git(root, *args).stdout.strip()


__all__ = ["exe", "git", "git_out"]
