"""psc —— PlotScope 统一命令行入口（仓库内 CLI 内核）。

设计见 ``tools/README.md`` 与工作区蓝图文档。当前为 Phase 1：
统一入口 + 统一 help（注册表驱动），命令实现转调既有入口，不搬动其代码。

- 源码直调：``python3 -m psc <命令>``（CI 与仓库内开发用这条，不依赖安装）
- 全局入口：``psc <命令>``（``psc install`` 装到 ~/.ps-deps/bin，从 cwd 定位仓库后转调本包）
"""

from __future__ import annotations

# 与 toolchain.json 的 app 版本对齐由 registry 在运行时读取；这里只给包级标识。
__all__ = ["__version_fallback__"]

__version_fallback__ = "0.0.0"
