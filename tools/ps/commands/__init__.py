"""一级命令的转调实现（Phase 1：实现不动，全部转调既有入口）。

随后续期逐域迁入：一个命令的真实实现定型后，把这里的转调换成直接调用。
"""

from __future__ import annotations

from .handlers import handle

__all__ = ["handle"]
