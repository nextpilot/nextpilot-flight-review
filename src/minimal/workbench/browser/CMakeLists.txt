find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

# workbench/browser：VSCode Workbench 的浏览器实现面。
#
# 目录对位：
#   workbench/Workbench      窗口骨架（SARibbonMainWindow 宿主）
#   parts/                   Part 基类 / Layout / 各区域 Part
#     activitybar/           ActivitybarPart + ActivityBar
#     editor/                EditorPart
#     panel/                 PanelPart
#     sidebar/               SidebarPart
#     statusbar/             StatusbarPart
#     views/                 ViewPane / ViewContainerModel
#     TitlebarPart             顶部 chrome（SARibbon 选型；VSCode TitlebarPart 对位）
#   actions/                 WorkbenchActions
#   ../services/themes/      WorkbenchThemeService（VSCode workbench/services/themes）
#
# 约束：不设 DockManager / RibbonManager 这类零价值转发层；ADS 与 SARibbon 的能力
# 由 Layout / 各 Part 直接使用。外壳不 include 任何业务视图头文件。
#
# OBJECT 库：承载视图层的自注册 TU（views/editor 声明 + provider 注册，同 TU 同次完成）。
# 静态库中未被引用的目标文件会被链接器丢弃、静态初始化不执行，
# 自注册会**静默失效**（声明进不了 ViewRegistry，openView 拿不到东西）。
# 主题：横向 GUI 基础设施（token 化配色 + 双主题 + QSS/palette）。
#
# 独立 OBJECT 库，而非并进 ps_workbench_browser：主题是**被依赖的服务**，不只外壳用——
# 功能专属视图（如数据源面板的状态圆点）也要从它取色。若把它塞进 ps_workbench_browser，
# 那些视图就得链接整个外壳库（且 OBJECT 库重复链接会撞符号）。
# 拆出来后：谁需要谁链 ps_workbench_theme，依赖关系是显式的。
add_library(ps_workbench_theme OBJECT
    ../services/themes/browser/WorkbenchThemeService.cpp
    ../services/themes/browser/WorkbenchThemeService.h
)
target_include_directories(ps_workbench_theme PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../services/themes/browser)
target_link_libraries(ps_workbench_theme PUBLIC ps_base_browser)
# ps_theme：纯 token 色表 / 取色函数在 platform/theme/common（ThemeTokens），本库只留
# 状态、QSS/palette 生成与图标/缩略图渲染。
target_link_libraries(ps_workbench_theme PUBLIC ps_configuration ps_log ps_statusbar ps_theme Qt6::Gui Qt6::Widgets Qt6::Core)
set_target_properties(ps_workbench_theme PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)

# 变换编辑器 + 在线调试对话框已迁至 libs/widget（ps_base_browser）：
# 这些是被 data / plot / protocol 多模块直接复用的通用控件，物理归属与 target 名一并纠正。
# 外工作台只按能力回调使用，不编译任何控件源文件，也不 include 控件头。

add_library(ps_workbench_browser OBJECT
    # --- 外壳层 ---
    # M4：VSCode Workbench 的 Part / Layout（6 个 Part + Layout）
    parts/Part.cpp
    parts/Part.h
    parts/Layout.cpp
    parts/Layout.h
    parts/titlebar/TitlebarPart.cpp
    parts/titlebar/TitlebarPart.h
    parts/activitybar/ActivitybarPart.cpp
    parts/activitybar/ActivitybarPart.h
    parts/sidebar/SidebarPart.cpp
    parts/sidebar/SidebarPart.h
    parts/panel/PanelPart.cpp
    parts/panel/PanelPart.h
    parts/editor/EditorPart.cpp
    parts/editor/EditorPart.h
    parts/statusbar/StatusbarPart.cpp
    parts/statusbar/StatusbarPart.h
    parts/views/ViewPane.cpp
    parts/views/ViewPane.h
    parts/views/ViewContainerModel.cpp
    parts/views/ViewContainerModel.h
    workbench/Workbench.cpp
    workbench/Workbench.h
    parts/activitybar/ActivityBar.cpp
    parts/activitybar/ActivityBar.h
    parts/views/ViewsService.cpp
    parts/views/ViewsService.h
    # --- 内置 Settings 贡献（VSCode workbench/contrib/settings 对位）---
    ../contrib/settings/browser/ConfigurationService.cpp
    ../contrib/settings/browser/ConfigurationService.h
    ../contrib/settings/browser/SettingsEditorWidget.cpp
    ../contrib/settings/browser/SettingsEditorWidget.h
    ../contrib/settings/browser/SettingsEditorProvider.cpp
    ../contrib/settings/browser/SettingsEditorProvider.h
    ../contrib/settings/browser/SettingsContribution.cpp
    ../contrib/settings/browser/SettingsContribution.h
    # --- 内置 File Explorer（VSCode workbench/contrib/files 对位）---
    ../contrib/files/browser/FileExplorerContribution.cpp
    ../contrib/files/browser/FileExplorerContribution.h
    ../contrib/files/browser/FileExplorerView.cpp
    ../contrib/files/browser/FileExplorerView.h
    ../contrib/files/browser/TextEditorProvider.cpp
    ../contrib/files/browser/TextEditorProvider.h
    ../contrib/files/browser/AbstractTextEditor.cpp
    ../contrib/files/browser/AbstractTextEditor.h
    ../contrib/files/browser/TextFileEditor.cpp
    ../contrib/files/browser/TextFileEditor.h
    # A0-M7i：编辑器最小可用增强（行号 / 语法高亮 / 查找替换）。
    ../contrib/files/browser/LineNumbers.cpp
    ../contrib/files/browser/LineNumbers.h
    ../contrib/files/browser/SyntaxHighlighter.cpp
    ../contrib/files/browser/SyntaxHighlighter.h
    ../contrib/files/browser/FindWidget.cpp
    ../contrib/files/browser/FindWidget.h
    ../contrib/files/browser/FindController.cpp
    ../contrib/files/browser/FindController.h
    parts/views/BuiltinWorkbenchViews.cpp
    workbench/WorkbenchStarter.cpp
    workbench/WorkbenchStarter.h
    workbench/BuiltinExtensions.cpp
    workbench/BuiltinExtensions.h
    ../services/editor/browser/EditorService.cpp
    ../services/editor/browser/EditorService.h
    ../services/extensions/browser/ExtensionService.cpp
    ../services/extensions/browser/ExtensionService.h
    # A0-M7d：外部扩展扫描 + 原生库加载（ps.native.v1，仅 QLibrary）。
    ../services/extensions/common/ExtensionScanner.cpp
    ../services/extensions/common/ExtensionScanner.h
    ../services/extensions/common/ps_native_abi.h
    ../services/extensions/browser/NativeExtensionLoader.cpp
    ../services/extensions/browser/NativeExtensionLoader.h
    # A0-M7o：--list-extensions 诊断输出（对位 ExtensionManagementCLI.ls()），不属产品入口。
    ../services/extensions/browser/ExtensionManagementCLI.cpp
    ../services/extensions/browser/ExtensionManagementCLI.h
    # 工作台内置视图声明/注册半：minimal 组合根启动时先声明容器与视图，再装 provider。
    parts/views/WorkbenchViewContributions.cpp
    parts/views/WorkbenchViewContributions.h
    ../contrib/quickaccess/browser/CommandPalette.cpp
    ../contrib/quickaccess/browser/CommandPalette.h
    ../contrib/quickaccess/browser/FuzzyScore.cpp
    ../contrib/quickaccess/browser/FuzzyScore.h
    ../contrib/quickaccess/browser/QuickAccessProvider.h
    ../contrib/keybindings/browser/KeybindingDialog.cpp
    ../contrib/keybindings/browser/KeybindingDialog.h
    # 业务对话框/面板都已迁出外壳，归各自的 contributions 声明；外壳只通过命令/意图触发。
    # 设置入口（preferences.open）：只转派到工作台内置 Settings editor，不提供界面。
    # 工作台只留骨架自有视图：诊断（diagnostics）+ 输出（workbench.panel.output）。
    # 「问题」「调试控制台」按 VSCode 内置 contrib 归位到 script 模块呈现层。
    # --- 诊断面板（dock.diagnostics）：注册树全景，走 diag.registries 取数（M2.8）---
    ../contrib/diagnostics/browser/DiagnosticsPanel.cpp
    ../contrib/diagnostics/browser/DiagnosticsPanel.h
    # --- 底部页签（dock.bottom，VS Code 语义）：输出 ---
    # 从工作台 LogService 的消息流取数据，不自行维护缓冲。
    ../contrib/output/browser/OutputPanel.cpp
    ../contrib/output/browser/OutputPanel.h
    # --- 资源 ---
    resources/icons.qrc
)
target_include_directories(ps_workbench_browser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/workbench
    ${CMAKE_CURRENT_SOURCE_DIR}/parts
    ${CMAKE_CURRENT_SOURCE_DIR}/parts/activitybar
    ${CMAKE_CURRENT_SOURCE_DIR}/parts/views
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/editor/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/extensions/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/extensions/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/settings/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/files/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/statusbar/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/quickaccess/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/keybindings/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../parts/views
    ${CMAKE_CURRENT_SOURCE_DIR}/theme
    # 注册半（BuiltinViewProviders）需要 gui/views 各面板的导出头（复审必修 2：
    # 工厂实现留在 parts/views，ps_workbench_browser 自己 include 自己的子目录，不沾装配层）。
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/output/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/diagnostics/browser)
# c8（契约 §11 链接关 / 验收 6）：ps_workbench_browser 的链接依赖**只许**是 libs 层
# （ps_workbench_actions / ps_configuration ps_log ps_statusbar / ps_commands / ps_keybinding / ps_workbench_theme / ps_base_browser / 其余 libs/*）
# 与 Qt；不许出现任何业务模块、工具箱、解析器库，也不含 fastplot / ps_protocol——
# 绘图在 plot 模块、协议在 protocol 模块，外壳零业务链接（A1a）。
# 装配权上移到组合根（exe / 装配层），工作台只接收 workbench 读回服务接口（经装配层注册）。
# 下方护栏在 configure 期硬拦。
target_link_libraries(ps_workbench_browser PUBLIC ps_workbench_actions ps_configuration ps_log ps_statusbar ps_product ps_commands ps_keybinding ps_workbench_theme ps_base_browser
                                    ps_workspace ps_environment ps_storage ps_notification ps_dialogs ps_telemetry
                                    ads::ads SARibbonBar::SARibbonBar
                                    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_workbench_browser PROPERTIES AUTOMOC ON AUTORCC ON)

# 工作台链接护栏（契约 §11 链接关 / 验收 6）：函数定义见 cmake/WorkbenchLinkGuard.cmake，
# 罩 ps_workbench_browser 与最小工作台 plotscope-minimal。
include(${CMAKE_SOURCE_DIR}/cmake/WorkbenchLinkGuard.cmake)
ps_guard_shell_links(ps_workbench_browser)

# （c8b），工作台目录不再持有引用模块呈现层头文件的源码。

# Windows：把 ads.dll 拷到本目录各可执行目标旁边，构建完即可直接运行/跑测试。
ps_deploy_windows_runtime_all()
