"""工具链域：清单、组件契约、注册表、门面命令、编排、结论。

包外只认这几样（其它模块都属于包内细节，不许被外面 import）：

    清单        manifest.py         DepsManifest       toolchain.json 是唯一声明处，代码不放版本号
    产物        artifacts.py        fetch_artifact     按清单选源取字节并解包（字节搬运在 utilities）
    源声明      core.DownloadSources                  组件声明「从哪下」，版本/哈希不在这里
    组件契约    core.ToolBase      六个契约动词 install / uninstall / check / repair / update / prepare
    注册表      core.ToolRegistry  子类即注册表，新增组件只写一个 class
    顺序        core.STAGES / CATEGORIES 与 in_stage_order / in_category_order / in_report_order
    落点表      registry.py         Registry           装完写、卸完删，渲染层只读
    门面命令    commands.py         六个动词的 Command 子类，按名字调到组件（本包是它们的户口）
    编排        director.py         按 stage 把某件事分发到每个组件
    结论        report.py           体检表、--json、失败项的修法

解包与用户配置文件不属于本包，属通用件（``runtime/utilities``）；组件直接调那边。

具体某个工具怎么装（GCC 用什么参数、Qt 走 aqt 还是离线包）不在这里，
在各域自己的文件里（``setup/gcc.py``、``setup/qt.py``）。这里不认识任何具体工具名。
"""

from __future__ import annotations

from .artifacts import fetch_artifact
from .core import (
    CATEGORIES,
    STAGES,
    DownloadSources,
    ToolBase,
    ToolRegistry,
    in_category_order,
    in_report_order,
    in_stage_order,
)
from .manifest import DepsManifest, read_rust_channel

__all__ = [
    "CATEGORIES",
    "STAGES",
    "DepsManifest",
    "DownloadSources",
    "ToolBase",
    "ToolRegistry",
    "in_category_order",
    "in_report_order",
    "in_stage_order",
    "fetch_artifact",
    "read_rust_channel",
]
