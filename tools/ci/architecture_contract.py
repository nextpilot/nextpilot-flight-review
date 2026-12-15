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
    # base/parts/storage：对位 VSCode base/parts/storage（IStorageDatabase / IStorage / Storage /
    # SQLiteStorageDatabase），只依赖 Qt Core/Sql，无 platform/workbench 依赖；上层 ps_storage(L3)
    # 的 AbstractStorageService 在它之上落盘。
    "ps_storage_base": 0,
    "ps_kernel": 0,
    "ps_dataset": 1,
    "ps_registry": 1,
    "ps_intent": 1,
    "ps_uischema": 1,
    # MenuIcons.cpp 用 WorkbenchThemeService::themeColor（ps_workbench_theme, L3）渲染图标，
    # 实质是 workbench UI 层组件，不是纯 L1 机制库；层号对齐其真实依赖，避免 L1→L3 倒挂。
    "ps_uischema_widgets": 3,
    "ps_protocol": 1,
    "ps_plot": 1,
    "fastplot": 1,
    "ps_lua": 1,
    "ps_context": 1,
    "ps_instantiation": 1,
    "ps_commands": 1,
    "ps_contextkey": 1,
    "ps_keybinding": 1,
    "ps_theme": 1,
    "ps_log": 1,
    "ps_markers": 1,
    "ps_configuration": 1,
    "ps_product": 1,
    "ps_base_browser": 1,
    "ps_parser": 1,
    # 解析器契约底座：ParserService/IByteSource/SPI，无 uischema 依赖，data.load 摄取用。
    "ps_parser_core": 1,
    # 内置解析器实现（CSV/CustomProtocol/Pspx 的 PS_REGISTER_PARSER 自注册 TU），L1 逻辑库。
    "ps_parsers_builtin": 1,
    "ps_arrow": 1,
    "ps_recording": 1,
    "ps_views": 3,
    "ps_editor_group_model": 3,
    # 内置 Scintilla 文本编辑器（从 L4 contrib 归位 minimal）：控件核心 widget + 贡献注册 contrib，
    # 只链 L0-L3 契约库（不链 ps_minimal L5 门面），层号对齐编辑器控件层 L3。
    "ps_editor_scintilla": 3,
    "ps_workbench_common": 3,
    "ps_actions": 3,
    "ps_contributions": 3,
    # debug common 契约（State/Breakpoint/DebugModel/IDebugService，对位 VSCode debug/common）；
    # 与 ps_actions 同属 L3 工作台契约层，被 L4 scripting contrib 与 L3 ps_editor_scintilla 消费。
    "ps_debug": 3,
    "ps_workbench_actions": 3,
    "ps_statusbar": 3,
    "ps_host": 3,
    "ps_app": 3,
    "ps_widgets": 3,
    "ps_workspace": 3,
    "ps_environment": 3,
    "ps_storage": 3,
    "ps_notification": 3,
    # platform/accessibility：IAccessibilityService 契约层（对位 accessibilityStatus 数据源）。
    # 实现库 ps_accessibility_service 由 ^ps_[a-z]+_service$ 模式认领，这里登记契约库本体。
    "ps_accessibility": 3,
    "ps_dialogs": 3,
    # platform/clipboard：IClipboardService 契约 + Qt 承载实现（对位 clipboardService.ts）。
    # 与 dialogs/notification 同属 platform 服务契约层；被 L3 ps_editor_scintilla 与
    # L5 fileActions contribution 消费（Copy/Paste 命令）。
    "ps_clipboard": 3,
    # 右键菜单宿主（contextview），与 notification/dialogs 同属 L3 工作台服务契约层。
    "ps_contextview": 3,
    # ITextModelService 通用 resolver（对位 VSCode TextModelResolverService）：
    # workbench 服务族，注册在 workbench.common.main.cpp，领域 contrib 只注册 contentProvider。
    "ps_textmodel_resolver": 3,
    # ILanguageService（对位 VSCode WorkbenchLanguageService）。
    # 与 textmodel_resolver 同属 workbench 服务族：注册在 workbench.common.main.cpp，
    # 被 L3 的 ps_editor_scintilla 消费。
    "ps_language_service": 3,
    # 工作副本登记/脏态/备份恢复服务（对位 VSCode workbench/services/workingCopy）：
    # 从 ps_workbench_browser(L5) 下沉为独立服务实现，供 L3 ps_editor_scintilla 合法调用。
    "ps_working_copy_service": 3,
    "ps_telemetry": 3,
    "ps_workbench_browser": 5,
    # workbench/contrib 下与内置编辑器装配相关的自注册 TU（files/codeEditor/debug）：
    # 属 workbench 层，依赖 L3 ps_editor_scintilla 是基准方向（workbench → editor）。
    "ps_workbench_contrib": 5,
    "ps_workbench_theme": 3,
    "ps_minimal": 5,
    # CLI/工作台共用的命令行解析与进程诊断层（对位 VSCode argvHelper + cliProcessMain）：
    # 消费 L3 的 ps_contributions，被 L6 入口产物链接，层号与入口支撑库一致。
    "ps_cli_core": 5,
    # headless command 入口的纯 Core service 装配（initHeadlessServices）：
    # 与 ps_cli_core 同为入口支撑库——消费 L3 的 ps_contributions，被 L6 的
    # plotscope / plotscope-cli 链接；不依赖同层 target，层号对齐 ps_cli_core=5。
    "ps_headless_services": 5,
    # 数据表格只读模型：纯 QtCore + ps_dataset，属数据地基 L1，被贡献与 headless 测试共用。
    "ps_data_tablemodel": 1,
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

# 第三方/vendored target：不属本仓库任何架构层，层契约守卫不参与判定。
# ps_ 前缀的 zlib/zstd/lz4/sqlite3/nanoarrow 是顶层 Dependencies.cmake 用 ps_ 名包装的
# 外部库，不是骨架内部库；L4 contrib/toolbox 链它们是正常的（否则 blf/mdf/rosbag2 解析器
# 无法用压缩/SQLite）。链接面守卫的 contrib/toolbox/plugin 分支同样放行这批名字。
# zlib/zlibstatic 是 Dependencies.cmake 的 FetchContent 回退分支里由上游 CMake 自己
# add_library 出来的裸名字（无 ps_ 前缀）：新机器没给 PS_LIBS_PREFIX 时必然走这条，
# 不登记就会以"未认领层号"在 configure 阶段直接 FATAL。
UNMAPPED_OK = (
    "ads",
    "lua",
    "scintilla",
    "lexilla",
    "zlib",
    "zlibstatic",
    "ps_zlib",
    "ps_zstd",
    "ps_lz4",
    "ps_sqlite3",
    "ps_nanoarrow",
)
LAYER_MIN_EDGES = 1

SHELL_TARGETS = ("ps_workbench_browser", "plotscope-minimal")
BUSINESS_TARGET_PREFIXES = ("ps_contrib_", "ps_module_", "ps_toolbox_", "ps_parser_", "ps_plugin_")
# contrib/<包> 下的 L1/L0 机制库（见 LAYER_EXACT），被活跃 contrib 直接调用：
# ps_protocol / ps_plot / fastplot 是协议页与绘图页的逻辑库；
# ps_dataset / ps_kernel / ps_foundation 是数据地基库，
# 数据工作台贡献经它们访问数据集。
# ps_parser（解析契约与格式注册）/ ps_context（摄取编排：读字节→扇出解析器→落库）
# 是 data.load 的 L1 逻辑库，数据工作台贡献经它们完成"打开文件→数据集"。
# 按层号由层契约守卫继续检查依赖方向。
L4_ALLOWED_INTERNAL_LINKS = (
    "ps_minimal",
    "ps_protocol",
    "ps_plot",
    "fastplot",
    "ps_dataset",
    "ps_kernel",
    "ps_foundation",
    "ps_recording",  # 录制（sink）独立模块：数据流出口，data 贡献经它开录制路
    "ps_data_tablemodel",
    "ps_parser_core",  # 解析器契约底座（ParserService/IByteSource/SPI），data.load 摄取链
    "ps_parsers_builtin",  # 内置解析器自注册实现（CSV/CustomProtocol/Pspx）
    "ps_context",  # 摄取编排（读字节→扇出解析器→落库 Dataset），data.load 编排层
    "ps_parser",  # 完整消息解析契约（IMessageParser→ParamSpec），toolbox 格式解析器实现它
    # uischema 系列是 LAYER_EXACT 登记的 L1 机制库（参数表单/属性面板 metadata + 渲染），
    # 源码在 contrib/common/uischema，被分类函数按路径判为 contrib；其包内 widgets 库
    # 链 ps_uischema 属实现拆分，不是 L4 反向依赖骨架。层契约守卫独立校验 L1→L3 方向。
    "ps_uischema",
    "ps_uischema_widgets",
    # 主题取色公共服务：ps_workbench_theme 是"谁需要谁链"的基础设施（见其 CMakeLists），
    # uischema_widgets 的 MenuIcons 用它渲染菜单图标，属正当消费而非反向依赖外壳。
    "ps_workbench_theme",
)
L4_TARGET_PREFIXES = {
    "contrib": "ps_contrib_",
    "toolbox": "ps_toolbox_",
    "plugin": "ps_plugin_",
}

MINIMAL_REQUIRED_LINKS = ("ads::ads", "SARibbonBar::SARibbonBar")
MINIMAL_FORBIDDEN_LINK_PATTERNS = (r"^node", r"^electron")
MINIMAL_FORBIDDEN_INCLUDE_REGEX = r'#[ \t]*include[ \t]*["<][^">]*(contrib|toolbox|plugin)/'
# editor/contrib/ 是基准编辑器内建贡献目录（find/suggest…），非业务目录；
# 业务只认 src/contrib，仍由 MINIMAL_FORBIDDEN_INCLUDE_REGEX 拦截。
MINIMAL_ALLOWED_INCLUDE_REGEX = r"^(workbench|editor)/contrib/"
MINIMAL_BUSINESS_HEADER_REGEX = r"^(Plot|Data|Script|Protocol|Report|Analysis|Automotive)"
MINIMAL_NODE_INCLUDE_REGEX = r'#[ \t]*include[ \t]*[<"](node|electron)[^">]*[">]'

CONTRIB_ACTIVE_TARGETS = (
    "ps_contrib_scripting",
    "ps_contrib_protocol",
    "ps_contrib_plot",
    "ps_contrib_dataload",
)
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
# 两条路径前缀都要拦：include 根是 src/minimal 时写作 "workbench/browser/..."，
# 从 src 根写作 "minimal/workbench/browser/..."——守卫用 `prefix in header` 匹配，
# 早先只列后者，导致 "workbench/browser/parts/statusbar/statusbarPart.h" 漏检。
CONTRIB_FORBIDDEN_INCLUDE_PREFIXES = (
    "minimal/workbench/browser/",
    "workbench/browser/parts/",
    "workbench/browser/workbench",
    "minimal/gui/",
    "gui/",
    "minimal/code/",
    "code/electron-browser/",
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
    # workbench/common/include/ 容器已在第2步"容器归零"删除（IThemeTokensService.h
    # 并入 platform/theme/common/themeService.h）。原针对该目录的 6 条 include 规则
    # 禁止的模式（DatasetRegistry/SourceRegistry/ExtensionRegistry/TransformHub/
    # IngestPipeline/Toolbox）已全部被上方 minimal/* 通用规则覆盖（GLOB_RECURSE
    # 覆盖整个 minimal 树），故随容器一并删除，防护不削弱；保留则 glob 覆盖为 0
    # 触发守卫失效自检 FATAL。凡新增接口头一律受 minimal/* 规则约束。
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
