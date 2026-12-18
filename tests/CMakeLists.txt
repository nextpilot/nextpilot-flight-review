find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test Sql)

# tests/ 为 Scintilla 白盒测试域，整体豁免目录可见性门禁（见 architecture-visibility.toml）。
# 这些测试直接驱动 Scintilla/Lexilla 内核（lexer 工厂、style/marker、SCI_* 消息），
# 需要 Scintilla 头。承载层目标 ps_editor_scintilla 已把这些头收敛为 PRIVATE，
# 不在 src 侧 PUBLIC 透传；这里只在 tests 目录补回 include 路径，src 面不受影响。
include_directories(
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/include
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/src
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/qt/ScintillaEditBase
    ${CMAKE_SOURCE_DIR}/src/3rdparty/lexilla/include
    ${CMAKE_SOURCE_DIR}/src/3rdparty/lexilla/lexlib
)

# 测试翻译单元同样显式 C++17：与 src/CMakeLists.txt 对齐。
# 只设 target 属性 CXX_STANDARD 17 不够——GCC 默认就是 gnu++17，CMake 判定默认已满足
# 便不写 -std，compile_commands.json 里也就没有；clang-tidy（clang 14，默认 C++14）
# 拿到 Qt 头会直接报 "Qt requires a C++17 compiler"。关掉 GNU 扩展才会强制写出
# -std=c++17，让构建与 clang-tidy 看到同一标准（A0-M7k）。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# doctest 2.4.11（src/3rdparty/doctest，单头文件，MIT）：include 路径由 INTERFACE target
# 承载，新测试目标链 ps_test_framework 即可，不再逐个手抄路径。
set(PS_DOCTEST_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/src/3rdparty/doctest)
add_library(ps_test_framework INTERFACE)
target_include_directories(ps_test_framework INTERFACE ${PS_DOCTEST_INCLUDE_DIR})

# 共享主干：DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN 只在 test_main.cpp 展开一次，其余测试 TU
# 只 include 头。这样多个测试文件能编进同一个可执行文件——按依赖闭包合并的前提。
add_library(ps_test_main STATIC test_main.cpp)
target_link_libraries(ps_test_main PUBLIC ps_test_framework)

# test_main.cpp 是 UTF-8 源码（注释是中文），但测试目标没有走 ps_set_warnings，
# 缺 /utf-8 时 MSVC 按当前代码页（936）解码，报 C4819「该文件包含不能在当前代码页
# 中表示的字符」。这里只补源/执行字符集口径，不动 /W4（doctest 头在 /W4 下的告警
# 不属于本仓库欠账）。
if(MSVC)
  target_compile_options(ps_test_main PRIVATE /utf-8)
endif()

# case 级 CTest 粒度：构建后跑 --list-test-cases，每个 TEST_CASE 注册一条记录。
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/DoctestDiscover.cmake)

# QuickPick / IQuickInputService 契约验收（Open With 候选列表地基）。
# 放公共区：quickinput 属壳平台层，workbench-only 与 full 两种配置都要覆盖。
# base/common 小件：symbols / idGenerator / functional / hierarchicalKind / stopwatch /
# range / lazy / numbers 的成员面单测（纯 Qt Core，无 DOM 依赖）。
add_executable(ps_test_common_utils test_common_utils.cpp)
target_include_directories(ps_test_common_utils PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_common_utils PRIVATE ps_test_main Qt6::Core Qt6::Gui)
set_target_properties(ps_test_common_utils PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_common_utils TEST_PREFIX "common_utils." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IL2LR5：无边框窗口四边/四角 resize 命中纯函数单测（跨平台、offscreen 稳定）。
add_executable(ps_test_window_resize test_window_resize.cpp)
target_include_directories(ps_test_window_resize PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal ${CMAKE_SOURCE_DIR}/src/minimal/platform/product/common)
target_link_libraries(ps_test_window_resize PRIVATE ps_test_main Qt6::Core Qt6::Gui)
set_target_properties(ps_test_window_resize PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_window_resize TEST_PREFIX "window_resize." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 无边框窗口 1px 外沿描边取色纯函数单测（fullscreen 排除 / 激活-失焦两色 / 回退）。
add_executable(ps_test_window_border test_window_border.cpp)
target_include_directories(ps_test_window_border PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal ${CMAKE_SOURCE_DIR}/src/minimal/platform/product/common)
target_link_libraries(ps_test_window_border PRIVATE ps_test_main Qt6::Core Qt6::Gui)
set_target_properties(ps_test_window_border PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_window_border TEST_PREFIX "window_border." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [Linux 拖拽贴边分屏] 标题栏可拖区命中判定纯函数单测（排除控件 / 全屏排除 / 最大化放行）。
add_executable(ps_test_window_drag test_window_drag.cpp)
target_include_directories(ps_test_window_drag PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_window_drag PRIVATE ps_test_main Qt6::Core Qt6::Gui)
set_target_properties(ps_test_window_drag PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_window_drag TEST_PREFIX "window_drag." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# paste 目标名增量命名纯函数单测（对位基准 incrementFileName simple 模式样例）。
add_executable(ps_test_paste_target test_paste_target.cpp)
target_include_directories(ps_test_paste_target PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_paste_target PRIVATE ps_test_main Qt6::Core)
set_target_properties(ps_test_paste_target PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_paste_target TEST_PREFIX "paste_target." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# copyRelativeFilePath 相对路径纯函数单测（根名 / 相对路径 / 界外回退）。
add_executable(ps_test_copy_relative_path test_copy_relative_path.cpp)
target_include_directories(ps_test_copy_relative_path PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_copy_relative_path PRIVATE ps_test_main Qt6::Core)
set_target_properties(ps_test_copy_relative_path PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_copy_relative_path TEST_PREFIX "copy_relative_path." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 系统回收站平台函数单测（gio 可用性分路 / 缺失路径 / 真实入回收站）。
add_executable(ps_test_trash_file test_trash_file.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/files/browser/fileActions.cpp)
target_include_directories(ps_test_trash_file PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
# fileActions.cpp 现在也含 registerFileActions（用到 CommandsRegistry），故补 ps_commands。
target_link_libraries(ps_test_trash_file PRIVATE ps_test_main ps_commands Qt6::Core)
set_target_properties(ps_test_trash_file PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_trash_file TEST_PREFIX "trash_file." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 文件操作命令语义集成验收（paste 移动/递归/增量、copyRelativeFilePath，走全局命令注册表）。
add_executable(ps_test_file_actions_semantics test_file_actions_semantics.cpp)
target_link_libraries(ps_test_file_actions_semantics PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_file_actions_semantics PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_file_actions_semantics TEST_PREFIX "file_actions_semantics." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# platform/policy 行为验收：文件策略源的差异广播与多源聚合（fileService 用替身，不碰真磁盘）。
add_executable(ps_test_policy_services test_policy_services.cpp)
target_link_libraries(ps_test_policy_services PRIVATE ps_test_main ps_policy Qt6::Core)
set_target_properties(ps_test_policy_services PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_policy_services TEST_PREFIX "policy." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# platform/keybinding 解析层验收：键位项、US 布局解析、chord 解析三态、移除声明与别名继承。
add_executable(ps_test_keybinding_resolver test_keybinding_resolver.cpp)
target_link_libraries(ps_test_keybinding_resolver PRIVATE ps_test_main ps_keybinding Qt6::Core)
set_target_properties(ps_test_keybinding_resolver PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_keybinding_resolver TEST_PREFIX "keybinding." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(ps_test_quick_input test_quick_input.cpp)
target_link_libraries(ps_test_quick_input PRIVATE ps_test_main
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_quick_input PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_quick_input TEST_PREFIX "quickinput." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 右键菜单链路验收（menuId / MenuService / ContextMenuService）。
add_executable(ps_test_context_menu test_context_menu.cpp)
target_link_libraries(ps_test_context_menu PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_context_menu PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_context_menu TEST_PREFIX "contextmenu." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# files.exclude 默认排除表纯函数单测（默认表逐字 / 不误伤 / wildcard 口径）。
add_executable(ps_test_explorer_exclude test_explorer_exclude.cpp)
target_include_directories(ps_test_explorer_exclude PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_exclude PRIVATE ps_test_main Qt6::Core Qt6::Gui)
set_target_properties(ps_test_explorer_exclude PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_explorer_exclude TEST_PREFIX "explorer_exclude." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 文件树键位表（纯函数映射逐键 + 真实树按键注入驱动命令；对位基准键位规则）。
# explorerCommandForKey 符号由 ps_workbench_browser ps_workbench_contrib ps_editor_scintilla（已并入 fileActions.contribution.cpp）提供。
add_executable(ps_test_explorer_keys test_explorer_keys.cpp)
target_include_directories(ps_test_explorer_keys PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_keys PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_explorer_keys PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_explorer_keys TEST_PREFIX "explorer_keys." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# refresh/collapse 命令集成验收（外部新增可见 / 展开集保持 / 全折叠 / .git 整棵隐藏）。
add_executable(ps_test_explorer_refresh test_explorer_refresh.cpp)
target_include_directories(ps_test_explorer_refresh PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_refresh PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_explorer_refresh PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_explorer_refresh TEST_PREFIX "explorer_refresh." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [E3 ①] EmptyView 空态占位（"No Folder Opened" + New File/Folder 可达入口；空态切换）。
add_executable(ps_test_explorer_emptyview test_explorer_emptyview.cpp)
target_include_directories(ps_test_explorer_emptyview PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_emptyview PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_explorer_emptyview PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_explorer_emptyview TEST_PREFIX "explorer_emptyview." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [E3 ②] OPEN EDITORS 子视图（默认隐藏 / 列表同步 / dirty 徽章 / 既有命令关闭）。
add_executable(ps_test_open_editors_view test_open_editors_view.cpp)
target_include_directories(ps_test_open_editors_view PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_open_editors_view PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey ps_editor_group_model
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_open_editors_view PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_open_editors_view TEST_PREFIX "open_editors_view." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [E3 ③] explorer.* / files.exclude schema 注册与消费（默认值逐字 / 自定义 pattern 隐藏）。
add_executable(ps_test_explorer_settings test_explorer_settings.cpp)
target_include_directories(ps_test_explorer_settings PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_settings PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_explorer_settings PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_explorer_settings TEST_PREFIX "explorer_settings." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [E3 ⑤] 拖拽目标判定纯函数（drop 落点裁决 / 自包含防护）。
add_executable(ps_test_explorer_dragdrop test_explorer_dragdrop.cpp)
target_include_directories(ps_test_explorer_dragdrop PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_dragdrop PRIVATE ps_test_main Qt6::Core)
set_target_properties(ps_test_explorer_dragdrop PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_explorer_dragdrop TEST_PREFIX "explorer_dragdrop." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# [E3 ⑥] inline 编辑（basename 选中 / Enter / Escape / 滚动取消 / create 落盘）。
add_executable(ps_test_explorer_inline_edit test_explorer_inline_edit.cpp)
target_include_directories(ps_test_explorer_inline_edit PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_test_explorer_inline_edit PRIVATE ps_test_main
    ps_actions ps_contextview ps_contextkey
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_configuration
    ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
    Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_test_explorer_inline_edit PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_explorer_inline_edit TEST_PREFIX "explorer_inline_edit." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 编辑器选型入口 OpenWithEditorPicker。
add_executable(ps_test_open_with_picker test_open_with_picker.cpp)
target_link_libraries(ps_test_open_with_picker PRIVATE ps_test_main
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_open_with_picker PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_open_with_picker TEST_PREFIX "openwith." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === minimal 测试集（两种模式都编）===
# 这些用例只依赖 src/minimal 骨架 + 两个轻量 contrib 夹具（hello 示例、scintillaeditor），
# 属于工作台自身的可扩展性 / 编辑器验收。按编译模式定义，src/minimal 所有模式必编，
# 它的测试同样两种模式都编：工作台模式与全量模式各建一份。
    # MenuId / MenuRegistry / ActionBar。
    add_executable(ps_test_actions test_actions.cpp)
    target_include_directories(ps_test_actions PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal/base/browser/ui
        ${CMAKE_SOURCE_DIR}/src/minimal/platform/actions/common
        ${CMAKE_SOURCE_DIR}/src/minimal/workbench/common)
    target_link_libraries(ps_test_actions PRIVATE ps_base_browser ps_actions ps_contributions ps_views ps_keybinding Qt6::Widgets Qt6::Gui Qt6::Core ps_test_main)
    set_target_properties(ps_test_actions PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_actions TEST_PREFIX "actions." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # ps_test_arrays：arrays.ts / sequence.ts 对位（分组 / 差集 / top / 去重 / 比较器族 / ArrayQueue / Sequence）。
    add_executable(ps_test_arrays test_arrays.cpp)
    target_link_libraries(ps_test_arrays PRIVATE ps_foundation ps_test_main)
    ps_doctest_discover_tests(ps_test_arrays TEST_PREFIX "arrays.")

    # ps_test_arrays_find：arraysFind.ts 对位（线性查找 / 单调二分 / MonotonousArray / 极值 / mapFindFirst）。
    add_executable(ps_test_arrays_find test_arrays_find.cpp)
    target_link_libraries(ps_test_arrays_find PRIVATE ps_foundation ps_test_main)
    ps_doctest_discover_tests(ps_test_arrays_find TEST_PREFIX "arraysFind.")

    # ps_commands：when 语法 / 编译缓存 / 上下文覆盖 / 键位冲突。
    add_executable(ps_test_command test_command.cpp)
    target_link_libraries(ps_test_command PRIVATE ps_commands ps_keybinding ps_test_main)
    set_target_properties(ps_test_command PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_command TEST_PREFIX "command.")

    # ps_test_cli_argv：CLI 参数层 VSCode 1.148.0 逐字对齐（OPTIONS / parseArgs / help / version）。
    add_executable(ps_test_cli_argv test_cli_argv.cpp)
    target_link_libraries(ps_test_cli_argv PRIVATE ps_environment Qt6::Core ps_test_main)
    set_target_properties(ps_test_cli_argv PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_cli_argv TEST_PREFIX "cli.argv.")

    # ps_test_editor_core：editor common/core E0 组①纯数据结构 13 文件契约验收
    # （对位基准 1.148.0 core 2d/ranges/misc/text + stringBuilder），纯 Qt Core headless。
    add_executable(ps_test_editor_core test_editor_core.cpp)
    target_include_directories(ps_test_editor_core PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
    target_link_libraries(ps_test_editor_core PRIVATE Qt6::Core ps_test_main)
    set_target_properties(ps_test_editor_core PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_editor_core TEST_PREFIX "editor.core.")

    # ps_test_editor_core_text_classifiers：字符/词分类器契约验收
    # （characterClassifier / wordCharacterClassifier / wordHelper / cursorColumns，
    # 含 base/common 的 charCode/uint/strings 依赖子集），纯 Qt Core headless。
    add_executable(ps_test_editor_core_text_classifiers test_editor_core_text_classifiers.cpp)
    target_include_directories(ps_test_editor_core_text_classifiers PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
    target_link_libraries(ps_test_editor_core_text_classifiers PRIVATE Qt6::Core ps_test_main)
    set_target_properties(ps_test_editor_core_text_classifiers PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_editor_core_text_classifiers TEST_PREFIX "editor.core.textClassifiers.")

    # ps_test_editor_core_edit_operations：编辑描述层（editOperation + edits/ 6 文件）
    # 与 abstractText 链（positionToOffsetImpl/positionToOffset/abstractText），含 base/common
    # 的 errors/arrays/arraysFind/assert/strings 依赖子集，纯 Qt Core headless。
    add_executable(ps_test_editor_core_edit_operations test_editor_core_edit_operations.cpp)
    target_include_directories(ps_test_editor_core_edit_operations PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
    target_link_libraries(ps_test_editor_core_edit_operations PRIVATE Qt6::Core ps_test_main)
    set_target_properties(ps_test_editor_core_edit_operations PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_editor_core_edit_operations TEST_PREFIX "editor.core.editOperations.")

    # ps_test_editor_core_text_change：textChange（文本变更记录/压缩）+ text/
    # getPositionOffsetTransformerFromTextModel + misc/indentation + editorColorRegistry，
    # editorColorRegistry 走 ps_theme colorUtils，headless。
    add_executable(ps_test_editor_core_text_change
        test_editor_core_text_change.cpp
        ${CMAKE_SOURCE_DIR}/src/minimal/editor/common/core/editorColorRegistry.cpp)
    target_include_directories(ps_test_editor_core_text_change PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal)
    target_link_libraries(ps_test_editor_core_text_change PRIVATE Qt6::Core Qt6::Gui ps_theme ps_test_main)
    set_target_properties(ps_test_editor_core_text_change PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_editor_core_text_change TEST_PREFIX "editor.core.textChange.")

    # ps_test_cli_args：shouldSpawnCliProcess 判据逐字对位 cli.ts:33-42（8 字段）。
    add_executable(ps_test_cli_args test_cli_args.cpp)
    target_link_libraries(ps_test_cli_args PRIVATE ps_cli_core ps_environment Qt6::Core ps_test_main)
    set_target_properties(ps_test_cli_args PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_cli_args TEST_PREFIX "cli.args.")

    # 贡献解析 + 注册表机制：均为 ps_actions/ps_contributions/ps_views 纯解析闭包，
    # 合并进一个 doctest exe（按 case 注册），减少可执行目标。
    add_executable(ps_test_contribution_parser
        test_contribution_parser.cpp)
    target_link_libraries(ps_test_contribution_parser PRIVATE ps_actions ps_contributions ps_views ps_extension_points
                                                          Qt6::Core ps_test_main)
    set_target_properties(ps_test_contribution_parser PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_contribution_parser TEST_PREFIX "contribution_parser.")

    add_executable(ps_test_instantiation test_instantiation.cpp)
    target_link_libraries(ps_test_instantiation PRIVATE ps_instantiation ps_test_main Qt6::Core)
    set_target_properties(ps_test_instantiation PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_instantiation TEST_PREFIX "instantiation.")

    # A0-M7h：五个 platform 服务面契约验收（workspace/environment/notification/dialogs/telemetry）。
    # 自检式自带 main（同 test_workbench_startup），不链 doctest——clang-tidy 增量门禁在
    # PS_BUILD_TESTS=OFF 下看不到 doctest include 路径，避免误报 file-not-found。
    add_executable(ps_test_platform_services test_platform_services.cpp)
    target_link_libraries(ps_test_platform_services PRIVATE ps_test_main
        ps_instantiation ps_workspace ps_environment ps_notification
        ps_dialogs ps_telemetry ps_log ps_notification_service ps_dialog_service ps_workspace_service
        ps_storage Qt6::Core Qt6::Sql)
    set_target_properties(ps_test_platform_services PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_platform_services TEST_PREFIX "platform_services.")
    # A0-M7p：IStorageService 契约验收（运行态键值与 settings 分家；自检式同上）。
    add_executable(ps_test_storage_service test_storage_service.cpp)
    target_link_libraries(ps_test_storage_service PRIVATE ps_storage ps_instantiation Qt6::Core Qt6::Sql ps_test_main)
    set_target_properties(ps_test_storage_service PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_storage_service TEST_PREFIX "storage_service.")

    # 中央区多页签识别：先画布后脚本编辑器（A0-M6c 阻塞项回归）。
    add_executable(ps_test_editor_part test_editor_part.cpp)
    target_link_libraries(ps_test_editor_part PRIVATE ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme Qt6::Widgets Qt6::Core ps_test_main)
    set_target_properties(ps_test_editor_part PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_part TEST_PREFIX "editor_part." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # EditorGroupModel 状态机（对位基准 editorGroupModel.ts）：纯 Qt Core，headless 自检式。
    add_executable(ps_test_editor_group_model test_editor_group_model.cpp)
    target_link_libraries(ps_test_editor_group_model PRIVATE ps_editor_group_model Qt6::Core ps_test_main)
    ps_doctest_discover_tests(ps_test_editor_group_model TEST_PREFIX "editor_group_model.")

    # 主题服务：IThemeService 实例面 + 全局 QSS 不产第三方选择器。
    add_executable(ps_test_theme_service test_theme_service.cpp)
    target_link_libraries(ps_test_theme_service PRIVATE ps_workbench_theme ps_language_service ps_configuration Qt6::Widgets Qt6::Core ps_test_main)
    set_target_properties(ps_test_theme_service PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_theme_service TEST_PREFIX "theme_service." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Workbench::startup 最小验收：组合根在 minimal 内，入口不再手工装配。
    add_executable(ps_test_workbench_startup test_workbench_startup.cpp)
    target_link_libraries(ps_test_workbench_startup PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_workbench_startup PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_workbench_startup TEST_PREFIX "workbench_startup." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Ribbon 当前页保持：重建/命令执行后页签不被打回第 0 页。
    add_executable(ps_test_ribbon_page test_ribbon_page.cpp)
    target_link_libraries(ps_test_ribbon_page PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_ribbon_page PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_ribbon_page TEST_PREFIX "ribbon." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")


    # minimal 可扩展闭环：父服务容器 + 贡献阶段 + hello 扩展激活。
    add_executable(ps_test_workbench_extensions test_workbench_extensions.cpp)
    target_link_libraries(ps_test_workbench_extensions PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views
        ps_contrib_examples_hello Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_workbench_extensions PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_workbench_extensions TEST_PREFIX "workbench_extensions." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # minimal 工作台基线：壳服务、设置入口、真实 settings 落盘/恢复。
    add_executable(ps_test_minimal_workbench test_minimal_workbench.cpp)
    target_link_libraries(ps_test_minimal_workbench PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Sql)
    set_target_properties(ps_test_minimal_workbench PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_minimal_workbench TEST_PREFIX "minimal_workbench." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Statusbar 生产方契约（A+C）：editorStatus 六项 / notificationsStatus bell /
    # accessibilityStatus prominent + AccessibilityService 全套契约。两模式都编（minimal 设施）。
    add_executable(ps_test_statusbar_contributions test_statusbar_contributions.cpp)
    target_link_libraries(ps_test_statusbar_contributions PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_accessibility_service ps_statusbar ps_textmodel_resolver
        ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_statusbar_contributions PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_statusbar_contributions TEST_PREFIX "statusbar_contrib." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # files.autoSave 控制器四模式触发语义（F13），回调注入假状态驱动。
    add_executable(ps_test_auto_save test_auto_save.cpp)
    target_link_libraries(ps_test_auto_save PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_accessibility_service ps_statusbar ps_textmodel_resolver
        ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_auto_save PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_auto_save TEST_PREFIX "auto_save." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 原 ps_test_text_editor（A0-M7h 手写文本编辑器的行号/缩进/括号/查找替换/高亮）
    # 随该编辑器退役一并移除；同等覆盖由 ps_test_scintilla_editor（Scintilla 唯一编辑器）承接。

    # 多视图断言（防抖单次同步、无 createInput 不造副本）。doctest 一个 exe，
    # 用例由 ps_doctest_discover_tests 注册成 case 级 CTest，不为每条用例单独建可执行文件。
    add_executable(ps_test_editor_multiview test_editor_multiview.cpp)
    # 防抖同步用例的作用对象是 Scintilla 编辑器（手写文本编辑器退役后按同口径迁移），
    # 故链接 ps_editor_scintilla 以取 provider/widget 头与实现。
    target_link_libraries(ps_test_editor_multiview PRIVATE
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_editor_multiview PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_multiview TEST_PREFIX "editor.multiview.")

    # 设置页校验器与搜索解析纯逻辑验收（headless，公共区）。
    add_executable(ps_test_settings_validation test_settings_validation.cpp)
    target_link_libraries(ps_test_settings_validation PRIVATE ps_test_main ps_configuration Qt6::Core)
    add_test(NAME ps_test_settings_validation COMMAND ps_test_settings_validation)

    add_executable(ps_test_settings_search test_settings_search.cpp)
    # header-only 解析层经 ps_configuration 的 PUBLIC include 根（src/minimal）可见。
    target_link_libraries(ps_test_settings_search PRIVATE ps_test_main ps_configuration Qt6::Core)
    add_test(NAME ps_test_settings_search COMMAND ps_test_settings_search)

    # 设置命令族纯逻辑验收（header-only）。
    add_executable(ps_test_settings_commands test_settings_commands.cpp)
    target_link_libraries(ps_test_settings_commands PRIVATE ps_test_main ps_configuration Qt6::Core Qt6::Gui)
    add_test(NAME ps_test_settings_commands COMMAND ps_test_settings_commands)

    # 设置行虚拟化账本纯逻辑验收（header-only，headless）。
    add_executable(ps_test_settings_tree_model test_settings_tree_model.cpp)
    target_link_libraries(ps_test_settings_tree_model PRIVATE ps_test_main ps_configuration Qt6::Core)
    add_test(NAME ps_test_settings_tree_model COMMAND ps_test_settings_tree_model)

    # SettingsEditor2Input 独立输入类契约（header-only，headless）。
    add_executable(ps_test_settings_editor_input test_settings_editor_input.cpp)
    target_link_libraries(ps_test_settings_editor_input PRIVATE ps_test_main ps_configuration Qt6::Core Qt6::Gui)
    add_test(NAME ps_test_settings_editor_input COMMAND ps_test_settings_editor_input)

    # EditorPane 注册表契约验收（editor.cpp 在 ps_workbench_browser ps_workbench_contrib ps_editor_scintilla）。
    add_executable(ps_test_editor_pane_registry test_editor_pane_registry.cpp)
    target_link_libraries(ps_test_editor_pane_registry PRIVATE
        ps_test_main ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views
        ps_configuration Qt6::Widgets Qt6::Gui Qt6::Core)
    add_test(NAME ps_test_editor_pane_registry COMMAND ps_test_editor_pane_registry)

    # Settings 入口 QTest 最小试点：真实鼠标/键盘事件，独立于 test_minimal_workbench。
    add_executable(ps_test_settings_qtest test_settings_qtest.cpp)
    target_link_libraries(ps_test_settings_qtest PRIVATE
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_settings_qtest PROPERTIES AUTOMOC ON)
    add_test(NAME ps_test_settings_qtest COMMAND ps_test_settings_qtest)
    set_tests_properties(ps_test_settings_qtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Scintilla 编辑器贡献：lexer 工厂、语言推断、编辑器注册与文件读写冒烟。
    add_executable(ps_test_scintilla_editor test_scintilla_editor.cpp)
    # contrib 现在只依赖 statusbar 公开接口（IStatusbarService），不再链外壳实现。
    target_link_libraries(ps_test_scintilla_editor PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_scintilla_editor PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_scintilla_editor TEST_PREFIX "scintilla_editor." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E1 zoneWidget 浮层基座：show/hide/relayout/annotation 让位/sash 边界。
    add_executable(ps_test_editor_zone_widget test_editor_zone_widget.cpp)
    target_link_libraries(ps_test_editor_zone_widget PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_zone_widget PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_zone_widget TEST_PREFIX "editor.zoneWidget." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 编辑器命令面：folding/linesOperations/wordOperations/cursorUndo/comment/indentation。
    add_executable(ps_test_editor_commands test_editor_commands.cpp)
    target_link_libraries(ps_test_editor_commands PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_commands PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_commands TEST_PREFIX "editor.commands." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 语言类编辑器贡献：editorState/links/linkedEditing/rename/parameterHints/quickAccess/
    # gotoSymbol/codeAction/hover/suggest 的命令面与模型逻辑。
    add_executable(ps_test_editor_language_contribs test_editor_language_contribs.cpp)
    target_link_libraries(ps_test_editor_language_contribs PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_language_contribs PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_language_contribs TEST_PREFIX "editor.contribs." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E2 bracketMatching：bracketPairsImpl 三查询 + BracketMatchingController
    # 呈现/动作面 + 贡献注册面。
    add_executable(ps_test_editor_bracket_matching test_editor_bracket_matching.cpp)
    target_link_libraries(ps_test_editor_bracket_matching PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_bracket_matching PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_bracket_matching TEST_PREFIX "editor.bracketMatching." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E2 wordHighlighter：出现处高亮（整词 + 大小写不敏感 + 跨行）+ F7/Shift+F7 导航
    # + 视图状态 + 贡献/动作注册面。
    add_executable(ps_test_editor_word_highlighter test_editor_word_highlighter.cpp)
    target_link_libraries(ps_test_editor_word_highlighter PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_word_highlighter PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_word_highlighter TEST_PREFIX "editor.wordHighlighter." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E0 契约：ICodeEditor 五组面（模型内容/位置选区/可见区滚动/编辑撤销）经基类指针调用。
    add_executable(ps_test_editor_contract test_editor_contract.cpp)
    target_link_libraries(ps_test_editor_contract PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_contract PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_contract TEST_PREFIX "editor.contract." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E2-C3 基础交互八单元：fontZoom / caretOperations / anchorSelect / insertFinalNewLine /
    # toggleTabFocusMode / wordPartOperations / unusualLineTerminators / inPlaceReplace。
    add_executable(ps_test_editor_basic_interactions test_editor_basic_interactions.cpp)
    target_link_libraries(ps_test_editor_basic_interactions PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_basic_interactions PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_basic_interactions TEST_PREFIX "editor.basicInteractions." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # E1 peekView：头部 title/meta/body 契约、IPeekViewService 互斥、peekView.* 色表。
    add_executable(ps_test_editor_peek_view test_editor_peek_view.cpp)
    target_link_libraries(ps_test_editor_peek_view PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_editor_peek_view PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_peek_view TEST_PREFIX "editor.peekView." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Scintilla minimap：editor.minimap.size 三档（proportional / fill / fit）的可见行为回归。
    add_executable(ps_test_scintilla_minimap test_scintilla_minimap.cpp)
    target_link_libraries(ps_test_scintilla_minimap PRIVATE ps_test_main
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_scintilla_minimap PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_scintilla_minimap TEST_PREFIX "minimap." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 语言层——contributes.languages + files.associations。
    # 断言名即 issue ⑦ 的验收项名（TEST_PREFIX 留空，CTest 名 = TEST_CASE 名）。
    add_executable(ps_test_language_association test_language_association.cpp)
    target_link_libraries(ps_test_language_association PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_contributions ps_views ps_language_service ps_configuration
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_language_association PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_language_association ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # === A0-M7d 原生外部扩展（IKZ621）===
    # fixture 库：最小 native parser 示例 + 缺符号反例（MODULE = 运行时 dlopen，不链接）。
    # 产物名跨平台/跨配置统一为 lib*.so（禁 Debug "d" 后缀、禁平台前缀/后缀差异），
    # 与 checked-in 示例 manifest 的 main 文件名保持一致，CI 全矩阵可复用同一 manifest。
    add_library(ps_fixture_native_sample MODULE native_ext/sample_parser_ext.cpp)
    target_include_directories(ps_fixture_native_sample PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal)
    set_target_properties(ps_fixture_native_sample PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    add_library(ps_fixture_native_nosym MODULE native_ext/no_symbol_ext.cpp)
    target_include_directories(ps_fixture_native_nosym PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal)
    set_target_properties(ps_fixture_native_nosym PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    # 对抗 fixture：vtable next 自环（评审阻断①回归——宿主必须 fail-closed 而非挂死）。
    add_library(ps_fixture_native_cycle MODULE native_ext/cycle_chain_ext.cpp)
    target_include_directories(ps_fixture_native_cycle PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal)
    set_target_properties(ps_fixture_native_cycle PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    add_executable(ps_test_native_extensions test_native_extensions.cpp)
    target_link_libraries(ps_test_native_extensions PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Core)
    target_compile_definitions(ps_test_native_extensions PRIVATE
        PS_FIXTURE_SAMPLE_LIB="$<TARGET_FILE:ps_fixture_native_sample>"
        PS_FIXTURE_NOSYM_LIB="$<TARGET_FILE:ps_fixture_native_nosym>"
        PS_FIXTURE_CYCLE_LIB="$<TARGET_FILE:ps_fixture_native_cycle>"
        PS_NATIVE_EXT_SAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/native_ext/samples")
    set_target_properties(ps_test_native_extensions PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_native_extensions TEST_PREFIX "native_extensions.")

    # 空工作台 / 扩展示例冒烟：offscreen 下启动；warning/critical/fatal 即非零退出。
    if(TARGET plotscope-minimal)
        add_test(NAME plotscope-minimal_smoke COMMAND plotscope-minimal --smoke)
        set_tests_properties(plotscope-minimal_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
    # 工作台驱动冒烟（对位基准 smoketest，见 src/minimal/workbench/services/driver/）：
    # 起窗 → 初始态/customizeLayout/togglePanel 三张 capturePage → terminate。
    # 任一 op 失败退出码非零即红；GUI 类串行锁与 ps_test_* 同一套。
    if(TARGET plotscope-minimal)
        add_test(NAME driver_workbench_demo
            COMMAND plotscope-minimal --enable-smoke-test-driver
                    --driver-script ${CMAKE_CURRENT_SOURCE_DIR}/automation/workbench-demo.json
                    --driver-out-dir ${CMAKE_CURRENT_BINARY_DIR}/driver-out)
        set_tests_properties(driver_workbench_demo PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            RESOURCE_LOCK ps_workbench_browser)
    endif()
    if(TARGET plotscope-minimal-cli)
        add_test(NAME plotscope-minimal-cli_version COMMAND plotscope-minimal-cli --version)
        add_test(NAME plotscope-minimal-cli_help COMMAND plotscope-minimal-cli --help)
        add_test(NAME plotscope-minimal-cli_contributions COMMAND plotscope-minimal-cli --contributions)
        add_test(NAME plotscope-minimal-cli_status COMMAND plotscope-minimal-cli --status)
    endif()
    # 四个产物命令集对称：GUI 与 headless CLI、minimal 与 contrib 都支持 --contributions。
    if(TARGET plotscope-minimal)
        add_test(NAME plotscope-minimal_contributions COMMAND plotscope-minimal --contributions)
        set_tests_properties(plotscope-minimal_contributions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()

# === 工作台模式到此为止 ===
# 下面的业务测试依赖外围 contrib 包，工作台模式不编，故提前返回。
# 返回前也要走一遍 DLL 部署，否则 Windows 上 workbench-only 的 ctest 找不到 ads.dll
# 直接 0xc0000135（全量分支末尾同样有这条）。
if(PS_WORKBENCH_ONLY)
    ps_deploy_windows_runtime_all()
    return()
endif()

# === 业务测试集：依赖 contrib / minimal，只在全量配置（WORKBENCH_ONLY=OFF）编译 ===
# 内置 File Explorer：声明、QFileSystemModel 根、文本打开与无匹配诊断。
add_executable(ps_test_file_explorer test_file_explorer.cpp)
    target_link_libraries(ps_test_file_explorer PRIVATE ps_test_main
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_file_explorer PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_file_explorer TEST_PREFIX "file_explorer." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # scripting 作为普通 Workbench Contribution：LuaEngine commands 通道 + 沙箱白名单（doctest）。
    add_executable(ps_test_lua_engine_workbench test_lua_engine_workbench.cpp)
    # ScriptCliContribution.cpp 在 ps_contrib_scripting OBJECT 库内，其 --script 命令
    # 引用 initHeadlessServices，故链 scripting 的测试须补链 ps_headless_services 解析符号。
    target_link_libraries(ps_test_lua_engine_workbench PRIVATE ps_contrib_scripting ps_headless_services ps_commands ps_test_main Qt6::Core)
    set_target_properties(ps_test_lua_engine_workbench PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_lua_engine_workbench TEST_PREFIX "lua_engine_workbench.")

    # IL0JGB：脚本调试贡献（VSCode debug 命令/Ribbon + ICodeEditor/IDebugService 接缝），doctest。
    # 同时链 scripting contrib 与内置编辑器 ps_editor_scintilla 的公开面，测跨包协作接缝。
    add_executable(ps_test_script_debug test_script_debug.cpp)
    target_link_libraries(ps_test_script_debug PRIVATE
        ps_contrib_scripting ps_headless_services ps_editor_scintilla ps_workbench_contrib ps_editor_scintilla ps_minimal
        ps_commands ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_script_debug PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_script_debug TEST_PREFIX "script_debug.")


    # 历史搜索 + 工作副本备份：同一 Workbench 依赖闭包，合并进一个 doctest exe 按 case 注册。
    # IHistoryService 导航历史 + SearchService 真实文本搜索；IWorkingCopyBackupService 崩溃恢复。
    add_executable(ps_test_history_search
        test_history_search.cpp
        test_working_copy_backup.cpp)
    target_link_libraries(ps_test_history_search PRIVATE
        ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        ps_commands ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Sql)
    set_target_properties(ps_test_history_search PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_history_search TEST_PREFIX "history_search.")

    # 数据模型解析服务契约（对位 ITextModelService）：file 资源解析与缓存、外置 provider 注册撤销。
    add_executable(ps_test_data_model_service test_data_model_service.cpp)
    target_compile_definitions(ps_test_data_model_service PRIVATE PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
    target_link_libraries(ps_test_data_model_service PRIVATE
        ps_dataengine_service ps_dataset ps_parsers_builtin ps_minimal ps_test_main
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_data_model_service PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_data_model_service TEST_PREFIX "dataModelService."
                              ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # dataset 工作台贡献：进程级数据中枢 + 命令/Ribbon 注册撤销 + 表格编辑器 provider + 登记表。
    # 数据贡献 + 迁移守卫：同一数据层依赖闭包，合并进一个 doctest exe 按 case 注册。
    add_executable(ps_test_dataset_contribution
        test_dataset_contribution.cpp
        test_migration_guards.cpp)
    target_include_directories(ps_test_dataset_contribution PRIVATE
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/dataload)
    target_compile_definitions(ps_test_dataset_contribution PRIVATE PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
    target_link_libraries(ps_test_dataset_contribution PRIVATE
        ps_contrib_dataload ps_dataengine_service ps_data_tablemodel ps_dataset ps_parsers_builtin ps_minimal
        ps_commands ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_dataset_contribution PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_dataset_contribution TEST_PREFIX "dataset."
                              ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 数据文件只读查看器：后缀裁决、真实 CSV 表格、同路径共用解析结果、只读与释放。
    add_executable(ps_test_data_file_viewer test_data_file_viewer.cpp)
    target_include_directories(ps_test_data_file_viewer PRIVATE
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/dataload)
    target_compile_definitions(ps_test_data_file_viewer PRIVATE PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
    # ulog/ulg 用例需要 ULog 解析器在表里：仅测试目标链入工具箱解析器，
    # 产品目标的解析器链接面不在本单元范围内。
    target_link_libraries(ps_test_data_file_viewer PRIVATE
        ps_contrib_dataload ps_dataengine_service ps_data_tablemodel ps_dataset ps_parsers_builtin ps_toolbox_autopilot ps_context ps_minimal
        ps_commands ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_data_file_viewer PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_data_file_viewer TEST_PREFIX "data_file_viewer."
                              ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 协议页作为 1:1 customEditor：声明 / 防冒名 / 资源匹配 / 四语义 / 撤销。
    add_executable(ps_test_protocol_editor test_protocol_editor.cpp)
    target_include_directories(ps_test_protocol_editor PRIVATE ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/protocol)
    target_link_libraries(ps_test_protocol_editor PRIVATE ps_test_main
        ps_contrib_protocol ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views
        ps_minimal Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_protocol_editor PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_protocol_editor TEST_PREFIX "protocol_editor." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(ps_test_plot_editor test_plot_editor.cpp)
    target_include_directories(ps_test_plot_editor PRIVATE ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/plotting)
    target_link_libraries(ps_test_plot_editor PRIVATE ps_test_main
        ps_contrib_plot ps_contrib_dataload ps_dataengine_service fastplot ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views
        ps_minimal Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_plot_editor PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_plot_editor TEST_PREFIX "plot_editor." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # === 注册机制独立验收 ===
    # === MCP stdio 桥契约测试（工作台模式也建）===
    # 直接调 mcp::handleRequest 纯函数（不经 stdin/stdout），注入本地 CommandsRegistry +
    # 真 AI 工具门面 + data.* stub，不依赖已退役的 App/Intent 与 Workbench 装配。
    # 只依赖 ps_minimal + 两个协议 TU + doctest 主干，故不受业务测试的工作台模式开关限制。
    # 覆盖 initialize/ping/tools/list schema 转换/tools/call 正常与 isError/未知 method/
    # notification 静默/错误响应构造/白名单拒绝/dispose 对称；验证 read_series 工具在目录里。
    add_executable(ps_test_mcp_bridge
        test_mcp_bridge.cpp
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/mcp/mcp_bridge.cpp
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/mcp/AiToolsCommands.cpp)
    target_include_directories(ps_test_mcp_bridge PRIVATE
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/mcp
        ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(ps_test_mcp_bridge PRIVATE ps_minimal ps_test_main Qt6::Core)
    set_target_properties(ps_test_mcp_bridge PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_mcp_bridge TEST_PREFIX "mcp.")

    # VSCode 1:1 平台契约验收（Event/Emitter、IReference/ReferenceCollection、
    # CancellationToken、URI/IExtUri/IUriIdentity、ITextModel、IProgress/IFileService）。
    # 纯头契约，只链 ps_minimal + doctest 主干，工作台模式也建。
    add_executable(ps_test_vscode_contracts test_vscode_contracts.cpp)
    target_link_libraries(ps_test_vscode_contracts PRIVATE ps_minimal ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_vscode_contracts PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_vscode_contracts TEST_PREFIX "contracts.")

    # dataset 通道经 ITextModelService 供绘图消费的端到端契约：dataset:/ 虚拟文档、
    # 共享引用、file:/ 挂起借条（等用户打开 ulg）、IFileService 能力探测。
    add_executable(ps_test_dataset_text_model test_dataset_text_model.cpp)
    target_include_directories(ps_test_dataset_text_model PRIVATE
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/dataload
        ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(ps_test_dataset_text_model PRIVATE
        ps_contrib_dataload ps_dataengine_service ps_minimal ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_test_main Qt6::Core)
    set_target_properties(ps_test_dataset_text_model PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_dataset_text_model TEST_PREFIX "dataset_text_model.")

    # Windows：业务测试里 ps_editor_part 链 ps_workbench_browser ps_workbench_contrib ps_editor_scintilla，需要 ads.dll 与 Qt DLL；
    # 测试目录也要走一遍部署，否则 ctest 直接 0xc0000135。
    ps_deploy_windows_runtime_all()

# zlib / sqlite3 由顶层 Dependencies 解析（ps_zlib / ps_sqlite3）。
# 这里只做兜底：单独把 tests/ 当独立工程用时退回系统库。
if(TARGET ps_zlib)
    set(PS_TEST_ZLIB ps_zlib)
else()
    find_package(ZLIB REQUIRED)
    set(PS_TEST_ZLIB ZLIB::ZLIB)
endif()
if(TARGET ps_sqlite3)
    set(PS_TEST_SQLITE ps_sqlite3)
else()
    find_package(SQLite3 REQUIRED)
    set(PS_TEST_SQLITE SQLite::SQLite3)
endif()

# === ps_dataset 独立链接验收 ===
# 故意只链 ps_dataset + Qt6::Core，不链 ps_context / host / module / extension。
# 任何 Dataset 对 core 业务类型的反向依赖都会在此链接失败。
add_executable(ps_test_dataset_standalone test_dataset_standalone.cpp)
target_link_libraries(ps_test_dataset_standalone PRIVATE ps_dataset Qt6::Core ps_test_main)
set_target_properties(ps_test_dataset_standalone PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_dataset_standalone TEST_PREFIX "ps_dataset_standalone.")

# ps_test_actions / ps_test_command / ps_test_contribution_parser / ps_test_instantiation
# 已上移到公共 minimal 测试集（两种模式都编），此处不再重复定义。

# 业务测试：工作台模式下不建（ps_test_parser_catalog）
if(NOT PS_WORKBENCH_ONLY)
# 数据格式身份表（dataset/common/datatypes）：声明 → 后缀/首行查询、合并、整批撤。
add_executable(ps_test_dataformat_registry test_dataformat_registry.cpp)
target_link_libraries(ps_test_dataformat_registry PRIVATE ps_dataformat Qt6::Core ps_test_main)
set_target_properties(ps_test_dataformat_registry PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_dataformat_registry TEST_PREFIX "ps_dataformat.")

add_executable(ps_test_parser_catalog test_parser_catalog.cpp)
# 需要真实解析器自注册进注册表：link OBJECT 库带进 CsvParser 等内置解析器 TU。
target_link_libraries(ps_test_parser_catalog PRIVATE ps_context ps_builtin_formats Qt6::Core ps_test_main)
set_target_properties(ps_test_parser_catalog PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_parser_catalog TEST_PREFIX "ps_parser_catalog.")

endif()


# === DataTableModel 验收（2.2.2）：懒加载分页 + 百万行 <100ms ===
# 只链 ps_data_tablemodel + ps_dataset + Qt Core；模型碰 Widgets 即编译失败。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_data_table）
add_executable(ps_test_data_table test_data_table.cpp)
target_link_libraries(ps_test_data_table PRIVATE ps_data_tablemodel ps_dataset Qt6::Core ps_test_main)
set_target_properties(ps_test_data_table PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_data_table TEST_PREFIX "ps_data_table.")

endif()

# A8b-M1 扩展注册表的 contributes 属性面：mount/unmount/owner 索引/整批撤回，只链 ps_actions ps_contributions ps_views。

# IConfigurationService：分层合并 / reset 单键 / unmount 残留诊断。
# 链 ps_assembly（adapter 头文件内联）+ Qt6::Core；SettingsStore 内存态，不碰 GUI。

# A8b-M1 扩展扫描：扫目录读 manifest.json，只登记 contributes，不链 GUI/toolbox。

# A8b-M2 视图注册表：视图声明 + registerViewProvider + unmount 整批撤，只链 ps_actions ps_contributions ps_views。

# A8b-M2 契约面：ISubscriptions/SubscriptionBag（补建 M1 e0 欠账接口）。

# schema 契约独立验收：只链 ps_uischema + foundation + Qt Core（headless，不拉 Widgets）。
add_executable(ps_test_uischema_standalone test_uischema_standalone.cpp)
target_link_libraries(ps_test_uischema_standalone PRIVATE ps_uischema ps_foundation Qt6::Core ps_test_main)
set_target_properties(ps_test_uischema_standalone PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_uischema_standalone TEST_PREFIX "ps_uischema_standalone.")

# TransformParam -> ParamSpec 适配链路验收（headless，链 core 但不拉 GUI）。
add_executable(ps_test_transform_adapter test_transform_adapter.cpp)
target_link_libraries(ps_test_transform_adapter PRIVATE ps_context ps_uischema Qt6::Core ps_test_main)
set_target_properties(ps_test_transform_adapter PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_transform_adapter TEST_PREFIX "ps_transform_adapter.")

# B8-a：Lua 脚本库 describe() 加载器验收（headless，链 script 模块 + core + foundation）。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_lua_script_library）
add_executable(ps_test_lua_script_library test_lua_script_library.cpp)
target_link_libraries(ps_test_lua_script_library PRIVATE ps_test_main
    ps_contrib_scripting ps_headless_services ps_context ps_uischema ps_foundation Qt6::Core)
set_target_properties(ps_test_lua_script_library PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_lua_script_library TEST_PREFIX "ps_lua_script_library.")

# M2.1：LuaEngine REPL 求值 + 输出 sink 验收（headless）。

endif()

# 有状态 Lua 过滤器引擎验收（headless，对齐 PJ4 FilterClass 契约）。

if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_filter_engine）
add_executable(ps_test_filter_engine test_filter_engine.cpp)
target_link_libraries(ps_test_filter_engine PRIVATE ps_test_main
    ps_contrib_scripting ps_headless_services ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_filter_engine PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_filter_engine TEST_PREFIX "ps_filter_engine.")

# 内置过滤器库 golden 验收（12 个 bundled Luau 过滤器，对齐 PJ4 builtin_golden_test）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_filter_catalogue）
add_executable(ps_test_filter_catalogue test_filter_catalogue.cpp)
target_link_libraries(ps_test_filter_catalogue PRIVATE ps_test_main
    ps_contrib_scripting ps_headless_services ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_filter_catalogue PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_filter_catalogue TEST_PREFIX "ps_filter_catalogue.")

# Marker 规则引擎 golden 验收（对齐 PJ4 marker_engine_test.cpp 的 DSL 语义）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_marker_engine）
add_executable(ps_test_marker_engine test_marker_engine.cpp)
target_link_libraries(ps_test_marker_engine PRIVATE ps_test_main
    ps_contrib_scripting ps_headless_services ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_marker_engine PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_marker_engine TEST_PREFIX "ps_marker_engine.")

# 脚本规则命令面接线（plot.markers.set / script.transform.eval）：Luau 标记规则与
# Lua 变换求值经命令总线端到端；全量模式闭包（依赖 MarkerEngine/LuaScriptLibrary）。
add_executable(ps_test_script_rule_commands test_script_rule_commands.cpp)
    target_include_directories(ps_test_script_rule_commands PRIVATE
        ${CMAKE_SOURCE_DIR}/src/plotscope/workbench/contrib/dataload)
    target_compile_definitions(ps_test_script_rule_commands PRIVATE PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
target_link_libraries(ps_test_script_rule_commands PRIVATE ps_test_main
    ps_contrib_scripting ps_contrib_dataload ps_dataengine_service ps_parsers_builtin ps_headless_services ps_context ps_uischema ps_foundation ps_minimal Qt6::Core)
set_target_properties(ps_test_script_rule_commands PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_script_rule_commands TEST_PREFIX "ps_script_rule_commands.")

# M2.6 Python 子进程桥（headless）：eval/崩溃隔离/超时强杀/shm 基准/写回 v2。
# 依赖宿主 python3 + numpy（找不到解释器时 status 明确报错，属环境问题非代码缺陷）。

endif()

# M2.4 批量处理验收（headless，走真实执行路径）：
# data.batch.run 失败明细 + 进度广播 + 分片边界取消 + keep 保留。


# M2.8：RegistryNode/RegistryTree 机制验收（上树/摘树/kind 查找/信号/树隔离）
# + diag.registries 意图验收（真实执行路径：App 装配 + dispatchViewAction）。

if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_dataset_tables）
add_executable(ps_test_dataset_tables test_dataset_tables.cpp)
target_include_directories(ps_test_dataset_tables PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_dataset_tables PRIVATE ps_test_main
    ps_contrib_dataload ps_dataengine_service ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_report
    ps_builtin_formats ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    # 测试已改造为"不依赖 App/AppContext"，但链接面残留 ps_app/ps_host/ps_recording
    # 不链三个已删除的旧架构库；
    # ps_contrib_scripting 的 ScriptCliContribution 引用 initHeadlessServices，补 ps_headless_services。
    ps_actions ps_contributions ps_views ps_headless_services ps_context Qt6::Core)
set_target_properties(ps_test_dataset_tables PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_dataset_tables TEST_PREFIX "ps_dataset_tables.")

# 摄取链 P0 回归验收：unbindParser 通道/上下文配对 + 连接对象生命周期。
# 最小闭包：ps_context（PUBLIC 传递 ps_dataset/ps_parser_core/Qt Network），不拖内置解析器。
if(NOT PS_WORKBENCH_ONLY)
add_executable(ps_test_ingest_pipeline test_ingest_pipeline.cpp)
target_link_libraries(ps_test_ingest_pipeline PRIVATE ps_test_main ps_context Qt6::Core)
set_target_properties(ps_test_ingest_pipeline PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_ingest_pipeline TEST_PREFIX "ps_ingest_pipeline.")
endif()

# 状态视图 golden 验收（对齐 PJ4 StateColors/StateSeriesAdapter/StateTransitionsView）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_state_view）
add_executable(ps_test_state_view test_state_view.cpp)
target_link_libraries(ps_test_state_view PRIVATE ps_test_main
    fastplot Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_state_view PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_state_view TEST_PREFIX "ps_state_view." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# B8-b：TransformField 输入控件输出契约验收（offscreen GUI，链 gui_transform + core）。

endif()

# === 协议逻辑资产（顺序段协议解码内核平移）===
# 纯逻辑测试：只依赖 ps_protocol + Qt Core，headless。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_protocol）
add_executable(ps_test_protocol test_protocol.cpp)
# ps_host/ps_recording 已删除的旧架构库，测试已不依赖（同 dataset_tables 清理），去掉。
target_link_libraries(ps_test_protocol PRIVATE ps_test_main
    ps_protocol ps_builtin_formats ps_context Qt6::Core)
target_compile_definitions(ps_test_protocol PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_protocol PROPERTIES AUTOMOC ON)
# 含性能断言（单轮解析 ≤ 5ms）。该断言度量的是单轮最坏耗时，
# 与并行调度强相关：-j4 下其他测试抢 CPU 时最坏轮次会被拉长到 5ms 以上而误红
# （CI 首次门禁即此现象）。用 RUN_SERIAL 让它在独占 CPU 下跑，保住断言不放宽。
# 走 discover 的 RUN_SERIAL 注入：doctest 化后测试名是 case 级（ps_protocol.*），
# configure 期那批测试尚未注册，旧的整 exe 名 set_tests_properties 是死代码。
ps_doctest_discover_tests(ps_test_protocol TEST_PREFIX "ps_protocol." RUN_SERIAL)

endif()

# === 统一变换 / Selection / 能力防错契约（headless）===
# 统一变换 / Selection / 能力防错契约（headless）；表达式求值走 Rust kernel。


# === GUI 契约测试 ===
# 独立可执行文件：GUI 依赖 Qt Widgets，与 headless 测试分开，
# 保证 headless（CLI）构建不被 Widgets 污染。

# === 工作台基线契约（Step 1）：不链任何业务模块/工具箱 ===
# 装配清单里一个业务目标都不出现；工作台若偷偷依赖业务，本目标编译即失败。

# === 模块段（Step 2 第 1 个）：工作台 + data 模块 ===
# 只链 data 模块与公共解析器；plot/script/protocol/analysis/report 的段归它们自己的文件，
# 这条目标里出现它们就说明段越界了（横向依赖会在链接期暴露）。

# === 新架构契约测试（Source 多数据源 + Parser SPI）===
# 独立可执行文件：只依赖 core + 扩展里的解析器，不需要 GUI。

# === fastplot 绘图库契约测试 ===
# 与 ps_test_gui 同理：Widgets 侧测试单独成可执行文件，offscreen 下跑。

if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_test）
add_executable(fastplot_test test_fastplot.cpp)
target_link_libraries(fastplot_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core ps_test_main)
set_target_properties(fastplot_test PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(fastplot_test TEST_PREFIX "fastplot." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === fastplot 术语对齐（Figure/Axes/Line/Bar + artist 模型）===

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_api_test）
add_executable(fastplot_api_test test_fastplot_api.cpp)
target_link_libraries(fastplot_api_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core ps_test_main)
set_target_properties(fastplot_api_test PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(fastplot_api_test TEST_PREFIX "fastplot_api." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === fastplot × ng 集成测试（真实 ULog → 内核 LOD → 绘制）===
# 这是"库能被 ng 直接调用"的可执行证明：链接 core + 扩展解析器，不碰老 src。

endif()

# === fastplot 仪表族：六个部件各画各的，互不认识 ===

if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_instruments_test）
add_executable(fastplot_instruments_test test_fastplot_instruments.cpp)
target_link_libraries(fastplot_instruments_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core ps_test_main)
set_target_properties(fastplot_instruments_test PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(fastplot_instruments_test TEST_PREFIX "fastplot_instruments." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === plot.instrument 意图 + 仪表视图（P5 接进 ng）===

endif()

# === 画布导出 / 视图状态 / 图例（P6：库能力接进 ng 视图层）===


# 报告模板贡献独立验收（M2.3 2.3.1）：只链 ps_actions ps_contributions ps_views + Qt Core，headless。


# MDF 4.x 解析器（T6.1）：SPI 直连验收，headless；fixture 用 ##DZ 压缩文件。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_mdf_parser）
add_executable(ps_test_mdf_parser test_mdf_parser.cpp)
target_link_libraries(ps_test_mdf_parser PRIVATE ps_parser_mdf ps_parser_rosbag2 Qt6::Core ${PS_TEST_ZLIB} ps_test_main)
target_compile_definitions(ps_test_mdf_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_mdf_parser PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_mdf_parser TEST_PREFIX "ps_mdf_parser.")

# ROS2 bag 解析器（T6.2）：SPI 直连验收，headless；fixture 由 make_rosbag2_demo.py 生成。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_rosbag2_parser）
add_executable(ps_test_rosbag2_parser test_rosbag2_parser.cpp)
target_link_libraries(ps_test_rosbag2_parser PRIVATE ps_parser_rosbag2 Qt6::Core ${PS_TEST_SQLITE} ps_test_main)
target_compile_definitions(ps_test_rosbag2_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_rosbag2_parser PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_rosbag2_parser TEST_PREFIX "ps_rosbag2_parser.")

# Vector BLF 解析器（T6.3）：SPI 直连验收，headless；fixture 为仓库内 demo_can.blf。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_blf_parser）
add_executable(ps_test_blf_parser test_blf_parser.cpp)
target_link_libraries(ps_test_blf_parser PRIVATE ps_parser_blf Qt6::Core ${PS_TEST_ZLIB} ps_test_main)
target_compile_definitions(ps_test_blf_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_blf_parser PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_blf_parser TEST_PREFIX "ps_blf_parser.")

# ArduPilot DataFlash（apbin）解析器（T6.3）：SPI 直连验收，headless；fixture 为 demo_apbin.bin。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_apbin_parser）
add_executable(ps_test_apbin_parser test_apbin_parser.cpp)
target_link_libraries(ps_test_apbin_parser PRIVATE ps_parser_apbin Qt6::Core ps_test_main)
target_compile_definitions(ps_test_apbin_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_apbin_parser PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_apbin_parser TEST_PREFIX "ps_apbin_parser.")

# Arrow 导入导出通道：标准 nanoarrow IPC reader 消费 + 时间归一 + null 往返，headless。

endif()

# ps_test_instantiation 已上移到公共 minimal 测试集（两种模式都编），此处不再重复定义。

# ps_workbench_common 契约验收：接口可编译 + NullWindow 全 no-op + Subscription。

# —— GUI 类测试串行化（抖动治理）——
# 这批用例各自要起完整 QApplication + MainWindow + dock 布局，在 offscreen 平台上还会
# 共用平台插件与字体缓存的全局状态。CI 用 ctest -j$(nproc)，4 核上十几个这类进程一起
# 起来会争 CPU/内存与这些共享资源：ps_workbench_browser ps_workbench_contrib ps_editor_scintilla 出现过「同一提交一次 SEGFAULT、重跑即过」的
# 抖动。RESOURCE_LOCK 只让持锁者之间互斥，纯逻辑测试照常并行，总时长几乎不变。
set(_ps_gui_tests
    ps_state_view
    ps_transform_field
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla
    fastplot
    fastplot_api
    fastplot_dataset
    fastplot_instruments
    ps_instrument
    ps_plot_io)
# 工作台模式下这些业务测试不注册，不能直接对全表设属性（找不到的 test 会让 configure 失败）。
set(_ps_gui_tests_existing)
foreach(_t IN LISTS _ps_gui_tests)
    if(TEST ${_t})
        list(APPEND _ps_gui_tests_existing ${_t})
    endif()
endforeach()
if(_ps_gui_tests_existing)
    set_tests_properties(${_ps_gui_tests_existing} PROPERTIES RESOURCE_LOCK ps_workbench_browser)
endif()

# Windows：测试目录也要部署 ads.dll。application 的三个目录各自调用过
# ps_deploy_windows_runtime_all()，tests 目录同样要调——CI 在 Windows 上跑 ctest 时，
# 可执行找不到 ads.dll 会直接 0xc0000135（STATUS_DLL_NOT_FOUND）。非 Windows 平台函数直接空转。
ps_deploy_windows_runtime_all()

# 快捷键归属回归：键位由全局派发载体独占（见 test_workbench_keybindings.cpp 头部）。
add_executable(ps_test_workbench_keybindings test_workbench_keybindings.cpp)
target_link_libraries(ps_test_workbench_keybindings PRIVATE ps_test_main
    ps_workbench_browser ps_workbench_contrib ps_editor_scintilla ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_workbench_keybindings PROPERTIES AUTOMOC ON)
ps_doctest_discover_tests(ps_test_workbench_keybindings TEST_PREFIX "workbench_keybindings." ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
