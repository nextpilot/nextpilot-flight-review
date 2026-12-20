"""psc 入口壳的安装：把 ``tools/psc`` 下的壳拷进 ``<root>/bin``，新终端敲 psc 即用。

壳从 cwd 定位仓库、与版本无关，所以全版本共享一个 bin 下的入口；
POSIX 装 ``psc``，Windows 装 ``psc.ps1`` + ``psc.cmd``（cmd 绕 ExecutionPolicy，两者同一实现）。
"""

from __future__ import annotations

import os
import shutil
from pathlib import Path


def install(repo_root: Path, deps_root: Path) -> None:
    """装入口壳；源文件缺失时安静跳过（不在裸机上造半个 bin）。"""
    names = ("psc.ps1", "psc.cmd") if os.name == "nt" else ("psc",)
    bindir = deps_root / "bin"
    for name in names:
        src = repo_root / "tools" / "psc" / name
        if not src.is_file():
            continue
        bindir.mkdir(parents=True, exist_ok=True)
        dst = bindir / name
        shutil.copyfile(src, dst)
        if name == "psc":
            dst.chmod(0o755)
