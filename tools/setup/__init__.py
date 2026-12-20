"""setup 域：工具链的装 / 卸 / 体检。

一 tool 一个文件（``gcc.py`` ``cmake.py`` …），通用能力在 ``runtime`` 底座里：
路径布局、平台策略、清单、下载、解包、进程、日志都由底座提供，本域只写组件。

分工口径（各组件各归其位）：
    容器只拼路径        runtime.env 的根与入口目录 / RepoPathLayout
    平台只答差异        runtime.env.PLATFORM
    清单只答清单        runtime.toolchain.DepsManifest
    网络只归取产物      runtime.utilities.fetch / fetch_file
    进程与日志          runtime.proc / runtime.log
    组件               本域一 tool 一个文件，六个契约动词 install / uninstall / check /
                        repair / update / prepare，实现需要的那几个
    顺序与分组          stage / category 两个字符串，词表与排序在 runtime.toolchain
    入口挂载            winterm.py / vscode.py / profile.py，挂载目标即组件

本域不出命令：``psc install`` 等六个一级命令由 ``runtime.toolchain.commands`` 提供，
按名字调到这里每个组件自己的同名方法；本域不认识 psc。

导入本包即把全部组件收进 ``ToolBase.__subclasses__()``：注册表靠 import，不靠名单。
"""

from __future__ import annotations

from pathlib import Path

from runtime.toolchain import ToolRegistry

# 按模板发现：目录下每个定义了 ToolBase 子类的文件自动进组件表。
# 新增一个工具 = 加一个文件并写 stage / category，不改这里、不改门面、不改顺序表。
_PACKAGE = Path(__file__).resolve().parent
PROBLEMS = ToolRegistry.load(_PACKAGE)

__all__ = ["PROBLEMS"]
