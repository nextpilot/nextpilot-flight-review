"""``python3 -m build`` 的入口件（这个文件名是 Python 包机制的要求）。

命令类与参数定义都在 ``commands.py``，与 ``psc build`` 同一份实现；本文件只把
``-m`` 这条路径接到那里。
"""

from __future__ import annotations

from .commands import main

if __name__ == "__main__":
    raise SystemExit(main())
