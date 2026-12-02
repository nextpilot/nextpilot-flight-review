#!/usr/bin/env python3
"""架构契约唯一真源。

`cmake/ArchitectureGuard.cmake`、`cmake/LayerContractGuard.cmake`、
`cmake/WorkbenchLinkGuard.cmake` 在 configure 时从本模块生成数据；
`tools/ci/check-architecture-contract.py` 直接 import 本模块做静态判定。
不要在 CMake 或检查器里复制前缀、层号、目录规则——改这里，两边一起生效。

契约对象：
  src/minimal  通用最小工作台（L5，零业务）
  src/contrib  普通 Workbench Contribution（L4，无 Extension 清单）
  src/toolbox  官方内置 Extension（L4，registerBuiltinExtension，随宿主编译）
  src/plugin   第三方 Extension（L4，registerExtension，运行时扫描 / C ABI / uischema）
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

VERSION = 1

CATEGORY_DIRS = {
    "minimal": "src/minimal",
    "contrib": "src/contrib",
    "toolbox": "src/toolbox",
    "plugin": "src/plugin",
}

# target 精确映射优先；未命中的 target 再按下面的有序前缀匹配。
LAYER_EXACT = {
    "ps_foundation": 0,
    "ps_kernel": 0,
    "ps_dataset": 1,
    "ps_registry": 1,
    "ps_intent": 1,
    "ps_uischema": 1,
    "ps_uischema_widgets": 1,
    "ps_protocol": 1,
    "fastplot": 1,
    "ps_lua": 1,
    "ps_context": 1,
    "ps_instantiation": 1,
    "ps_commands": 1,
    "ps_contextkey": 1,
    "ps_keybinding": 1,
    "ps_theme": 1,
    "ps_log": 1,
    "ps_configuration": 1,
    "ps_product": 1,
    "ps_base_browser": 1,
    "ps_parser": 1,
    "ps_business_registry": 1,
    "ps_arrow": 1,
    "ps_recording": 1,
    "ps_views": 3,
    "ps_workbench": 3,
    "ps_actions": 3,
    "ps_contributions": 3,
    "ps_workbench_actions": 3,
    "ps_statusbar": 3,
    "ps_host": 3,
    "ps_app": 3,
    "ps_widgets": 3,
    "ps_workspace_service": 3,
    "ps_environment_service": 3,
    "ps_storage_service": 3,
    "ps_notification_service": 3,
    "ps_dialogs_service": 3,
    "ps_telemetry_service": 3,
    "ps_gui": 5,
    "ps_gui_theme": 3,
    "ps_minimal": 5,
    "ps_data_tablemodel": 4,
}

# 顺序敏感：L4 前缀必须在通用 service 前缀之前。
LAYER_PATTERNS = (
    ("^ps_contrib_", 4),
    ("^ps_module_", 4),
    ("^ps_toolbox_", 4),
    ("^ps_parser_", 4),
    ("^ps_plugin_", 4),
    ("^ps_[a-z]+_service$", 3),
    ("^plotscope", 6),
)

UNMAPPED_OK = ("ads", "lua")
LAYER_MIN_EDGES = 1

SHELL_TARGETS = ("ps_gui", "plotscope-minimal")
BUSINESS_TARGET_PREFIXES = ("ps_contrib_", "ps_module_", "ps_toolbox_", "ps_parser_", "ps_plugin_")
L4_ALLOWED_INTERNAL_LINKS = ("ps_minimal",)
L4_TARGET_PREFIXES = {
    "contrib": "ps_contrib_",
    "toolbox": "ps_toolbox_",
    "plugin": "ps_plugin_",
}

MINIMAL_REQUIRED_LINKS = ("ads::ads", "SARibbonBar::SARibbonBar")
MINIMAL_FORBIDDEN_LINK_PATTERNS = (r"^node", r"^electron")
MINIMAL_FORBIDDEN_INCLUDE_REGEX = r'#[ \t]*include[ \t]*["<][^">]*(contrib|toolbox|plugin)/'
MINIMAL_ALLOWED_INCLUDE_REGEX = r"^workbench/contrib/"
MINIMAL_BUSINESS_HEADER_REGEX = r"^(Plot|Data|Script|Protocol|Report|Analysis|Automotive)"
MINIMAL_NODE_INCLUDE_REGEX = r'#[ \t]*include[ \t]*[<"](node|electron)[^">]*[">]'

CONTRIB_ACTIVE_TARGETS = ("ps_contrib_scripting",)
CONTRIB_EXAMPLE_TARGETS = ("ps_contrib_examples_hello",)
CONTRIB_REQUIRED_TOKENS = ("registerWorkbenchContribution2",)
CONTRIB_FORBIDDEN_TOKENS = (
    "ExtensionDescription",
    "activationEvents",
    "contributes",
    "registerBuiltinExtension",
    "registerExtension",
    "PS_REGISTER_EXTENSION",
)
# 业务包不许直接 include 外壳实现；ps_minimal 公开面仍然可 include。
CONTRIB_FORBIDDEN_INCLUDE_PREFIXES = (
    "minimal/workbench/browser/",
    "minimal/gui/",
    "minimal/code/",
)

TOOLBOX_LEGACY = True
TOOLBOX_REQUIRED_TOKENS = ("registerBuiltinExtension", "ExtensionDescription", "activationEvents", "contributes")
TOOLBOX_FORBIDDEN_TOKENS = ("registerExtension", "ExtensionScanner", "NativeExtensionLoader")

PLUGIN_REQUIRED_TOKENS = ("registerExtension",)
PLUGIN_FORBIDDEN_TOKENS = ("registerBuiltinExtension",)

BUSINESS_MODULE_ID_REGEX = r'"(data|plot|script|protocol|report|analysis|automotive|workspace|settings|mod)\.[a-zA-Z]'
BUSINESS_OP_REGEX = (
    r'QStringLiteral\("(data|plot|script|protocol|report|analysis|automotive|workspace|settings)\.'
    r'[a-zA-Z.]*"\)'
)

LEGACY_CONTRACTS = (
    "AppContext",
    "IWorkspace.h",
    "IWindow.h",
    "ExtensionRegistration",
    "PS_REGISTER_EXTENSION",
    "plotscope::host",
)
LEGACY_ROOTS = (
    "src/minimal",
    "src/code",
    "src/contrib/examples",
    "src/contrib/report",
)

# ArchitectureGuard 的 include 规则（glob|禁止正则|说明）也从这里发。
# 新增/删除规则只改本表；CMake 里的守卫不再保留第二份。
INCLUDE_RULES = (
    ("minimal/*", "Dataset[.]h", "空工作台禁止 include Dataset.h（业务数据）"),
    ("minimal/*", "DatasetRegistry[.]h", "空工作台禁止 include DatasetRegistry.h（业务数据）"),
    ("minimal/*", "SourceRegistry[.]h", "空工作台禁止 include SourceRegistry.h（业务数据）"),
    ("minimal/*", "IngestPipeline[.]h", "空工作台禁止 include IngestPipeline.h（业务摄取）"),
    ("minimal/*", "Transform[.]h", "空工作台禁止 include Transform.h（业务变换）"),
    ("minimal/*", "IMessageParser[.]h", "空工作台禁止 include 解析器接口"),
    ("minimal/*", "Toolbox[.]h", "空工作台禁止 include toolbox 头"),
    ("minimal/*", "ExtensionRegistry[.]h", "空工作台禁止 include 扩展注册表头（贡献由装配期注入）"),
    ("minimal/base/browser/ui/*", "Dataset[.]h", "通用控件库禁止 include Dataset.h（走能力注入采样）"),
    ("minimal/base/browser/ui/*", "SourceRegistry[.]h", "通用控件库禁止 include SourceRegistry.h"),
    ("minimal/base/browser/ui/*", "Transform[.]h", "通用控件库禁止 include Transform.h"),
    ("minimal/base/browser/ui/*", "ExtensionRegistry[.]h", "通用控件库禁止 include 扩展注册表"),
    ("minimal/workbench/common/include/*", "DatasetRegistry[.]h", "工作台接口层禁止 include 数据集仓库头"),
    ("minimal/workbench/common/include/*", "SourceRegistry[.]h", "工作台接口层禁止 include 数据源仓库头"),
    ("minimal/workbench/common/include/*", "ExtensionRegistry[.]h", "工作台接口层禁止 include 扩展注册表头"),
    ("minimal/workbench/common/include/*", "TransformHub[.]h", "工作台接口层禁止 include 变换 hub 头"),
    ("minimal/workbench/common/include/*", "IngestPipeline[.]h", "工作台接口层禁止 include 摄取管道头"),
    ("minimal/workbench/common/include/*", "Toolbox[.]h", "工作台接口层禁止 include toolbox 头"),
    ("contrib/*", "SARibbonMainWindow[.]h", "业务包禁止 include 工作台外壳实现（只许 ps_minimal 公开面）"),
)


def cmake_str(value: object) -> str:
    text = str(value)
    return text.replace("\\", "\\\\").replace('"', '\\"').replace(";", "\\;")


def cmake_list(values: tuple[str, ...] | list[str]) -> str:
    return ";".join(cmake_str(value) for value in values)


def emit_cmake(path: Path) -> None:
    lines = [
        "# 由 tools/ci/architecture_contract.py 生成；不要手改。",
        f"set(PS_CONTRACT_VERSION {VERSION})",
        f'set(PS_CONTRACT_LAYER_EXACT "{cmake_list([f"{k}={v}" for k, v in LAYER_EXACT.items()])}")',
        f'set(PS_CONTRACT_LAYER_PATTERNS "{cmake_list([f"{k}={v}" for k, v in LAYER_PATTERNS])}")',
        f'set(PS_CONTRACT_UNMAPPED_OK "{cmake_list(UNMAPPED_OK)}")',
        f"set(PS_CONTRACT_LAYER_MIN_EDGES {LAYER_MIN_EDGES})",
        f'set(PS_CONTRACT_SHELL_TARGETS "{cmake_list(SHELL_TARGETS)}")',
        f'set(PS_CONTRACT_BUSINESS_TARGET_PREFIXES "{cmake_list(BUSINESS_TARGET_PREFIXES)}")',
        f'set(PS_CONTRACT_L4_ALLOWED_INTERNAL_LINKS "{cmake_list(L4_ALLOWED_INTERNAL_LINKS)}")',
        f'set(PS_CONTRACT_MINIMAL_REQUIRED_LINKS "{cmake_list(MINIMAL_REQUIRED_LINKS)}")',
        f'set(PS_CONTRACT_MINIMAL_FORBIDDEN_LINK_PATTERNS "{cmake_list(MINIMAL_FORBIDDEN_LINK_PATTERNS)}")',
        f'set(PS_CONTRACT_MINIMAL_FORBIDDEN_INCLUDE_REGEX "{cmake_str(MINIMAL_FORBIDDEN_INCLUDE_REGEX)}")',
        f'set(PS_CONTRACT_MINIMAL_ALLOWED_INCLUDE_REGEX "{cmake_str(MINIMAL_ALLOWED_INCLUDE_REGEX)}")',
        f'set(PS_CONTRACT_MINIMAL_BUSINESS_HEADER_REGEX "{cmake_str(MINIMAL_BUSINESS_HEADER_REGEX)}")',
        f'set(PS_CONTRACT_MINIMAL_NODE_INCLUDE_REGEX "{cmake_str(MINIMAL_NODE_INCLUDE_REGEX)}")',
        f'set(PS_CONTRACT_CONTRIB_ACTIVE_TARGETS "{cmake_list(CONTRIB_ACTIVE_TARGETS)}")',
        f'set(PS_CONTRACT_CONTRIB_EXAMPLE_TARGETS "{cmake_list(CONTRIB_EXAMPLE_TARGETS)}")',
        f'set(PS_CONTRACT_CONTRIB_REQUIRED_TOKENS "{cmake_list(CONTRIB_REQUIRED_TOKENS)}")',
        f'set(PS_CONTRACT_CONTRIB_FORBIDDEN_TOKENS "{cmake_list(CONTRIB_FORBIDDEN_TOKENS)}")',
        f'set(PS_CONTRACT_CONTRIB_FORBIDDEN_INCLUDE_PREFIXES "{cmake_list(CONTRIB_FORBIDDEN_INCLUDE_PREFIXES)}")',
        f"set(PS_CONTRACT_TOOLBOX_LEGACY {'ON' if TOOLBOX_LEGACY else 'OFF'})",
        f'set(PS_CONTRACT_TOOLBOX_REQUIRED_TOKENS "{cmake_list(TOOLBOX_REQUIRED_TOKENS)}")',
        f'set(PS_CONTRACT_TOOLBOX_FORBIDDEN_TOKENS "{cmake_list(TOOLBOX_FORBIDDEN_TOKENS)}")',
        f'set(PS_CONTRACT_PLUGIN_REQUIRED_TOKENS "{cmake_list(PLUGIN_REQUIRED_TOKENS)}")',
        f'set(PS_CONTRACT_PLUGIN_FORBIDDEN_TOKENS "{cmake_list(PLUGIN_FORBIDDEN_TOKENS)}")',
        f'set(PS_CONTRACT_BUSINESS_MODULE_ID_REGEX "{cmake_str(BUSINESS_MODULE_ID_REGEX)}")',
        f'set(PS_CONTRACT_BUSINESS_OP_REGEX "{cmake_str(BUSINESS_OP_REGEX)}")',
        f'set(PS_CONTRACT_LEGACY_CONTRACTS "{cmake_list(LEGACY_CONTRACTS)}")',
        f'set(PS_CONTRACT_LEGACY_ROOTS "{cmake_list(LEGACY_ROOTS)}")',
        f'set(PS_CONTRACT_INCLUDE_RULES "{cmake_list([f"{g}|{r}|{w}" for g, r, w in INCLUDE_RULES])}")',
        "",
    ]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines), encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument("--emit-cmake", type=Path, required=True, help="生成 CMake 变量文件")
    args = parser.parse_args(argv)
    emit_cmake(args.emit_cmake)
    return 0


if __name__ == "__main__":
    sys.exit(main())
