"""写用户自己的配置文件：先备份、写后校验、不过就还原。

这里只有原语，不认识任何具体目标（$PROFILE、VSCode settings、终端 fragment 都在各域文件里）：
.vscode / 终端这些文件属于用户，写坏一次就是白屏或终端起不来，所以宁可失败也不留半截内容。
"""

from __future__ import annotations

import shutil
from collections.abc import Callable
from pathlib import Path

from runtime import log


def backup(path: Path) -> Path | None:
    """改用户配置前留一份 <file>.ps-setup.bak（只保留最近一份，不堆垃圾）。"""
    if not path.is_file():
        return None
    bak = path.with_name(path.name + ".ps-setup.bak")
    try:
        shutil.copy2(path, bak)
    except OSError as e:
        log.info(f"备份 {path} 失败（{e}），放弃修改以免丢配置")
        raise
    return bak


def write(path: Path, text: str, validate: Callable[[str], None] | None = None) -> None:
    """写用户配置：先备份、后校验，校验不过自动还原。"""
    old = path.read_text(encoding="utf-8", errors="ignore") if path.is_file() else None
    bak = backup(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    if validate is None:
        return
    try:
        validate(text)
    except Exception as e:
        if old is not None:
            path.write_text(old, encoding="utf-8")
        raise RuntimeError(f"{path} 写入后校验失败（{e}），已还原" + (f"，备份 {bak}" if bak else "")) from e


def quote_ps(value: str) -> str:
    """PowerShell 单引号字面量：内部单引号写两遍。"""
    return "'" + value.replace("'", "''") + "'"
