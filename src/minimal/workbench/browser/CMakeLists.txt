find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

# workbench/browser：VSCode Workbench 的浏览器实现面。
#
# 目录对位：
#   workbench/Workbench      窗口骨架（SARibbonMainWindow 宿主）
#   parts/                   Part 基类 / Layout / 各区域 Part
#     activitybar/           activitybarPart（ActivitybarPart 编排 + ActivityBar 控件本体）
#     editor/                EditorPart
#     panel/                 PanelPart
#     sidebar/               SidebarPart
#     statusbar/             StatusbarPart
#     views/                 ViewPane / ViewContainerModel
#     TitlebarPart             顶部 chrome（SARibbon 选型；VSCode TitlebarPart 对位）
#   workbench.contribution   工作台骨架 contributes 声明（VSCode browser/workbench.contribution.ts）
#   actions/                 骨架 Action2（layoutActions，VSCode browser/actions/layoutActions.ts）
#   ../services/themes/      WorkbenchThemeService（VSCode workbench/services/themes）
#
# 约束：不设 DockManager / RibbonManager 这类零价值转发层；ADS 与 SARibbon 的能力
# 由 Layout / 各 Part 直接使用。外壳不 include 任何业务视图头文件。
#
# OBJECT 库：承载视图层的自注册 TU（views/editor 声明 + provider 注册，同 TU 同次完成）。
# 静态库中未被引用的目标文件会被链接器丢弃、静态初始化不执行，
# 自注册会**静默失效**（声明进不了 ViewsRegistry，openView 拿不到东西）。
# 主题：横向 GUI 基础设施（token 化配色 + 双主题 + QSS/palette）。
#
# 独立 OBJECT 库，而非并进 ps_workbench_browser：主题是**被依赖的服务**，不只外壳用——
# 功能专属视图（如数据源面板的状态圆点）也要从它取色。若把它塞进 ps_workbench_browser，
# 那些视图就得链接整个外壳库（且 OBJECT 库重复链接会撞符号）。
# 拆出来后：谁需要谁链 ps_workbench_theme，依赖关系是显式的。
add_library(ps_workbench_theme OBJECT
    ../services/themes/browser/workbenchThemeService.cpp
    ../services/themes/browser/workbenchThemeService.h
    # workbench 语义色注册，对位基准 workbench/common/theme.ts（模块加载即 registerColor）。
    ../common/theme.cpp
    ../common/theme.h
    ../services/themes/common/themeExtensionPoints.cpp
    ../services/themes/common/themeExtensionPoints.h
    # 主题服务契约（IWorkbenchThemeService + 主题扩展点契约族），对位基准
    # workbench/services/themes/common/workbenchThemeService.ts。
    ../services/themes/common/workbenchThemeService.h
    # 文件类型图标资源下沉到 theme 层（P1-5 依赖倒置）：fileIconFor 在本库消费，
    # qrc 必须同库，headless 只链 theme 服务时资源才可用。
    media/filetypeIcons.qrc
)
target_include_directories(ps_workbench_theme PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/themes/browser
    ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_workbench_theme PUBLIC ps_base_browser)
# ps_theme：纯 token 色表 / 取色函数在 platform/theme/common（theme），本库只留
# 状态、QSS/palette 生成与图标/缩略图渲染。
target_link_libraries(ps_workbench_theme PUBLIC ps_configuration ps_log ps_statusbar ps_theme Qt6::Gui Qt6::Widgets Qt6::Core)
set_target_properties(ps_workbench_theme PROPERTIES AUTOMOC ON AUTORCC ON POSITION_INDEPENDENT_CODE ON)

# 变换编辑器 + 在线调试对话框已迁至 libs/widget（ps_base_browser）：
# 这些是被 data / plot / protocol 多模块直接复用的通用控件，物理归属与 target 名一并纠正。
# 外工作台只按能力回调使用，不编译任何控件源文件，也不 include 控件头。

add_library(ps_workbench_browser OBJECT
    # --- 外壳层 ---
    # VSCode Workbench 的 Part / Layout（6 个 Part + Layout）
    part.cpp
    part.h
    layout.cpp
    layout.h
    parts/titlebar/titlebarPart.cpp
    parts/titlebar/titlebarPart.h
    parts/activitybar/activitybarPart.cpp
    parts/activitybar/activitybarPart.h
    parts/sidebar/sidebarPart.cpp
    parts/sidebar/sidebarPart.h
    parts/panel/panelPart.cpp
    parts/panel/panelPart.h
    # 阶段3：panel/auxiliarybar 显隐动作按 VSCode parts/*/actions.ts 归位（Action2）。
    parts/panel/panelActions.cpp
    parts/panel/panelActions.h
    parts/auxiliarybar/auxiliaryBarPart.cpp
    parts/auxiliarybar/auxiliaryBarPart.h
    parts/auxiliarybar/auxiliaryBarActions.cpp
    parts/auxiliarybar/auxiliaryBarActions.h
    parts/editor/editorPart.cpp
    parts/editor/editorPart.h
    # VSCode breadcrumbsModel.ts / breadcrumbsControl.ts：面包屑模型与控制条
    # （每编辑器视图一条，随组内容容器存活；编辑器不再参与这条链路）。
    parts/editor/breadcrumbsModel.cpp
    parts/editor/breadcrumbsModel.h
    parts/editor/breadcrumbsControl.cpp
    parts/editor/breadcrumbsControl.h
    # VSCode editorGroupWatermark.ts：空组水印（字标 + 快捷键条目）。
    parts/editor/editorGroupWatermark.cpp
    parts/editor/editorGroupWatermark.h
    # --- editorCommands（对位 browser/parts/editor/editorCommands.ts）：编辑器组命令 ---
    parts/editor/editorCommands.cpp
    parts/editor/editorCommands.h
    # VSCode editorStatus.ts：编辑器活动状态栏项（selection/indent/encoding/EOL/mode/info）。
    parts/editor/editorStatus.cpp
    parts/editor/editorStatus.h
    parts/editor/editorAutoSave.cpp
    parts/editor/editorAutoSave.h
    # VSCode multiEditorTabsControl.ts：页签双击语义（pin / 组尺寸切换分支，header-only）。
    parts/editor/multiEditorTabsControl.h
    parts/statusbar/statusbarPart.cpp
    parts/statusbar/statusbarPart.h
    # VSCode 通知中心 UI（onDidChangeNotification → toast + 中心列表 + 进度 + 行为按钮）。
    parts/notifications/notificationsCenter.cpp
    parts/notifications/notificationsCenter.h
    # VSCode notificationsStatus.ts：通知中心状态栏项（bell + 未读计数）。
    parts/notifications/notificationsStatus.cpp
    parts/notifications/notificationsStatus.h
    # VSCode accessibilityStatus.ts：Screen Reader Mode 状态栏项（prominent，条件显示）。
    ../contrib/accessibility/browser/accessibilityStatus.cpp
    ../contrib/accessibility/browser/accessibilityStatus.h
    parts/views/viewPane.cpp
    parts/views/viewPane.h
    ../services/views/common/viewContainerModel.cpp
    ../services/views/common/viewContainerModel.h
    workbench.cpp
    workbench.h
    # VSCode EditorPane 契约（vs/workbench/browser/editor.ts:24-162 对位）
    editor.cpp
    editor.h
    # VSCode DialogService 的真实 UI 渲染器（onWillShowDialog → QMessageBox/QInputDialog）。
    parts/dialogs/dialogHandler.cpp
    parts/dialogs/dialogHandler.h
    workbench.contribution.cpp
    workbench.contribution.h
    ../workbench.common.main.cpp
    ../workbench.common.main.h
    ../services/views/browser/viewsService.cpp
    ../services/views/browser/viewsService.h
    ../services/views/common/viewsService.h
    # services/driver：对位基准 src/vs/workbench/services/driver/（工作台自动化与截图驱动）
    ../services/driver/browser/driver.cpp
    ../services/driver/browser/driver.h
    # --- 内置 Settings 贡献（VSCode workbench/contrib/preferences 对位）---
    ../contrib/preferences/browser/settingsWidgets.cpp
    ../contrib/preferences/browser/settingsWidgets.h
    ../contrib/preferences/browser/settingsEditor2.cpp
    ../contrib/preferences/browser/settingsEditor2.h
    # 设置页输入与模型按基准落在 services/preferences/common（对位 preferencesEditorInput.ts /
    # preferencesModels.ts），不再放在 contrib/preferences/browser 下。
    ../services/preferences/common/preferencesEditorInput.h
    ../services/preferences/common/preferencesModels.h
    ../contrib/preferences/browser/preferences.contribution.cpp
    ../contrib/preferences/browser/preferences.contribution.h
    # --- 主题命令贡献（VSCode workbench/contrib/themes/browser/themes.contribution.ts 对位）---
    ../contrib/themes/browser/themes.contribution.cpp
    ../contrib/themes/browser/themes.contribution.h
    # --- 内置 File Explorer（VSCode workbench/contrib/files 对位）---
    ../contrib/files/browser/explorerFileContrib.cpp
    ../contrib/files/browser/explorerFileContrib.h
    ../contrib/files/browser/explorerViewlet.cpp
    ../contrib/files/browser/explorerViewlet.h
    ../contrib/files/browser/fileActions.contribution.cpp
    ../contrib/files/browser/fileActions.contribution.h
    # --- fileActions.cpp（对位 fileActions.ts）：paste 增量命名 / 相对路径 / 拖拽目标 / 回收站 ---
    ../contrib/files/browser/fileActions.cpp
    ../contrib/files/browser/fileActions.h
    # --- fileConstants.h（对位 fileConstants.ts）：命令 id 常量（openToSide / openWith）---
    ../contrib/files/browser/fileConstants.h
    # --- fileCommands（对位 fileCommands.ts）：openAndPassFocus ---
    ../contrib/files/browser/fileCommands.cpp
    ../contrib/files/browser/fileCommands.h
    # --- views/explorerView（对位 views/explorerView.ts）：视图标题条命令 ---
    ../contrib/files/browser/views/explorerView.cpp
    ../contrib/files/browser/views/explorerView.h
    # --- E2/E2-R1：files.contribution.h 默认排除表（决策纯函数）---
    ../contrib/files/browser/files.contribution.h
    # C10 骨架：search / debug 服务契约（后续 lua 编辑器对接，注释标明当前范围）。
    ../services/search/common/searchService.cpp
    ../services/search/common/searchService.h
    # 查询/结果契约（SearchProviderType / QueryType / IPatternInfo / ISearchQuery / IFileMatch /
    # ISearchComplete / ISearchResultProvider），对位基准 services/search/common/search.ts。
    ../services/search/common/search.h
    ../contrib/debug/browser/debugService.cpp
    ../contrib/debug/browser/debugService.h
    ../services/editor/browser/editorService.cpp
    ../services/editor/browser/editorService.h
    # OpenWithEditorPicker（对位基准 vs/workbench/services/editor/browser/openWithEditorPicker.ts）：
    # 编辑器候选 QuickPick；与 QuickInput/editorResolverService 同目标避免跨库符号。
    ../services/editor/browser/openWithEditorPicker.cpp
    ../services/editor/browser/openWithEditorPicker.h
    # IHistoryService 导航历史（对位基准 workbench/services/history）：editorService 打开成功后
    # 经 notifyOpened 入栈，goBack/goForward 重开；与 editorService 同库避免跨库符号。
    ../services/history/browser/historyService.cpp
    ../services/history/browser/historyService.h
    # GoFilter / GoScope 契约，对位基准 services/history/common/history.ts。
    ../services/history/common/history.h
    # IWorkingCopyService / IWorkingCopyBackupService / Tracker 已下沉为独立服务库
    # ps_working_copy_service（见 services/workingCopy/CMakeLists.txt），本目标改为链接它：
    # ps_editor_scintilla 也需调用同一服务，服务归位后避免倒挂。
    ../services/extensions/browser/extensionService.cpp
    ../services/extensions/browser/extensionService.h
    # 外部扩展扫描 + 原生库加载（ps.native.v1，仅 QLibrary）。
    ../../platform/extensionManagement/common/extensionsScannerService.cpp
    ../../platform/extensionManagement/common/extensionsScannerService.h
    ../services/extensions/common/extensions.h
    ../../platform/extensionManagement/common/ps_native_abi.h
    ../services/extensions/browser/extensionsScannerService.cpp
    ../services/extensions/browser/extensionsScannerService.h
    # 扩展管理 CLI 全套（对位 ExtensionManagementCLI 5 个公开方法），不属产品入口。
    ../../platform/extensionManagement/common/extensionManagementCLI.cpp
    ../../platform/extensionManagement/common/extensionManagementCLI.h
    # 扩展管理骨架（对位 abstractExtensionManagementService.ts）+ node 层落地子类
    # （对位 node/extensionManagementService.ts）。
    ../../platform/extensionManagement/common/abstractExtensionManagementService.cpp
    ../../platform/extensionManagement/common/abstractExtensionManagementService.h
    ../../platform/extensionManagement/node/extensionManagementService.cpp
    ../../platform/extensionManagement/node/extensionManagementService.h
    # 工作台内置视图声明/注册半：minimal 组合根启动时先声明容器与视图，再装 provider。
    parts/views/viewsViewlet.cpp
    parts/views/viewsViewlet.h
    ../../platform/quickinput/common/quickAccess.cpp
    ../../platform/quickinput/common/quickAccess.h
    # QuickInputService / IQuickPick 按基准落地（Open With 候选列表地基）。
    ../../platform/quickinput/common/quickInput.h
    ../../platform/quickinput/browser/quickInput.cpp
    ../../platform/quickinput/browser/quickInput.h
    ../../platform/quickinput/browser/quickInputController.cpp
    ../../platform/quickinput/browser/quickInputController.h
    ../../platform/quickinput/browser/quickInputService.cpp
    ../../platform/quickinput/browser/quickInputService.h
    ../../base/common/fuzzyScorer.cpp
    ../../base/common/fuzzyScorer.h
    ../../base/common/glob.cpp
    ../../base/common/markdownLinks.cpp
    ../../platform/quickinput/common/quickAccess.h
    # QuickAccessController（对位 quickAccess.ts）：IQuickInputService.quickAccess 的调度面。
    ../../platform/quickinput/browser/quickAccess.cpp
    ../../platform/quickinput/browser/quickAccess.h
    # 自出候选的 provider 基类（对位 platform/quickinput/browser/pickerQuickAccess.ts）。
    ../../platform/quickinput/browser/pickerQuickAccess.cpp
    ../../platform/quickinput/browser/pickerQuickAccess.h
    # 命令候选基类（对位 platform/quickinput/browser/commandsQuickAccess.ts）。
    ../../platform/quickinput/browser/commandsQuickAccess.cpp
    ../../platform/quickinput/browser/commandsQuickAccess.h
    # 命令候选来源（对位 workbench/contrib/quickaccess/browser/commandsQuickAccess.ts）。
    ../contrib/quickaccess/browser/commandsQuickAccess.cpp
    ../contrib/quickaccess/browser/commandsQuickAccess.h
    # 默认前缀 / 工作区符号（对位 workbench/contrib/search/browser/）。
    ../contrib/search/browser/anythingQuickAccess.cpp
    ../contrib/search/browser/anythingQuickAccess.h
    ../contrib/search/browser/symbolsQuickAccess.cpp
    ../contrib/search/browser/symbolsQuickAccess.h
    # 帮助（对位 platform/quickinput/browser/helpQuickAccess.ts）：平台层 provider，注册在壳里。
    ../../platform/quickinput/browser/helpQuickAccess.cpp
    ../../platform/quickinput/browser/helpQuickAccess.h
    ../contrib/keybindings/browser/keybindings.contribution.cpp
    ../contrib/keybindings/browser/keybindings.contribution.h
    # 业务对话框/面板都已迁出外壳，归各自的 contributions 声明；外壳只通过命令/意图触发。
    # 设置入口（preferences.open）：只转派到工作台内置 Settings editor，不提供界面。
    # 工作台自有三个底部视图（对位 VSCode 内置 contrib output / markers / debug）：
    # 输出、问题（warn/error 清单）、调试控制台（debug 事件）。三者数据源同为
    # Workbench 的 LogService，零业务依赖；自造 DiagnosticsPanel 已删。
    # --- 底部页签（dock.bottom，VS Code 语义）：输出 ---
    ../contrib/output/browser/outputView.cpp
    ../contrib/output/browser/outputView.h
    # OutputService / OutputViewFilters 实现，对位基准 contrib/output/browser/outputServices.ts
    # （契约 IOutputService 仍在 services/output/common/output.h）。
    ../contrib/output/browser/outputServices.h
    # --- 问题面板（workbench.panel.markers，对位 markersView.ts / MarkersView）---
    ../contrib/markers/browser/markersView.cpp
    ../contrib/markers/browser/markersView.h
    # --- 问题计数状态栏项（status.problems，对位 markers.contribution.ts MarkersStatusBarContributions）---
    ../contrib/markers/browser/markers.contribution.cpp
    ../contrib/markers/browser/markers.contribution.h
    # --- 调试控制台（workbench.panel.repl，对位 repl.ts / Repl）---
    ../contrib/debug/browser/repl.cpp
    ../contrib/debug/browser/repl.h
    # --- 资源 ---
    media/icons.qrc
)
target_include_directories(ps_workbench_browser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    # 以 minimal 根为 include 根，跨目录头一律写全路径
    # （editor/common/... 、workbench/services/... ），不再把 contrib 目录塞进 include 路径。
    ${CMAKE_SOURCE_DIR}/src/minimal
    ${CMAKE_CURRENT_SOURCE_DIR}/parts
    ${CMAKE_CURRENT_SOURCE_DIR}/parts/activitybar
    ${CMAKE_CURRENT_SOURCE_DIR}/parts/views
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/editor/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/editor/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/driver/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/extensions/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/extensions/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/preferences/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/files/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../services/statusbar/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../../platform/quickinput/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/keybindings/browser
    ${CMAKE_CURRENT_SOURCE_DIR}/../parts/views
    ${CMAKE_CURRENT_SOURCE_DIR}/theme
    # 注册半（BuiltinViewProviders）需要 gui/views 各面板的导出头（复审必修 2：
    # 工厂实现留在 parts/views，ps_workbench_browser 自己 include 自己的子目录，不沾装配层）。
    ${CMAKE_CURRENT_SOURCE_DIR}/../contrib/output/browser)
# 链接关：ps_workbench_browser 的链接依赖**只许**是 libs 层
# （ps_workbench_actions / ps_configuration ps_log ps_statusbar / ps_commands / ps_keybinding / ps_workbench_theme / ps_base_browser / 其余 libs/*）
# 与 Qt；不许出现任何业务模块、工具箱、解析器库，也不含 fastplot / ps_protocol——
# 绘图在 plot 模块、协议在 protocol 模块，外壳零业务链接。
# 装配权上移到组合根（exe / 装配层），工作台只接收 workbench 读回服务接口（经装配层注册）。
# 下方护栏在 configure 期硬拦。
target_link_libraries(ps_workbench_browser PUBLIC ps_workbench_actions ps_debug ps_configuration ps_log ps_statusbar ps_product ps_commands ps_keybinding ps_workbench_theme ps_base_browser ps_notification_service ps_accessibility_service ps_dialog_service ps_textmodel_resolver ps_workspace_service ps_clipboard ps_working_copy_service
                                    ps_workspace ps_environment ps_storage ps_notification ps_dialogs ps_telemetry ps_markers ps_editor_group_model
                                    ps_contextview ps_language_service ps_extension_points
                                    ads::ads SARibbonBar::SARibbonBar
                                    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Svg)
set_target_properties(ps_workbench_browser PROPERTIES AUTOMOC ON AUTORCC ON)

# 工作台链接护栏：函数定义见 cmake/WorkbenchLinkGuard.cmake，
# 罩 ps_workbench_browser 与最小工作台 plotscope-minimal。
ps_guard_shell_links(ps_workbench_browser)

# （c8b），工作台目录不再持有引用模块呈现层头文件的源码。

# Windows：把 ads.dll 拷到本目录各可执行目标旁边，构建完即可直接运行/跑测试。
ps_deploy_windows_runtime_all()
