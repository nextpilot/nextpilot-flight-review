find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)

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

# case 级 CTest 粒度：构建后跑 --list-test-cases，每个 TEST_CASE 注册一条记录。
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/DoctestDiscover.cmake)

# === 工作台模式（PS_WORKBENCH_ONLY=ON）：只建 src/minimal 的测试 ===
# contrib / toolbox 在裸壳阶段不参与编译与测试；下方历史用例大量引用业务模块与已退役概念，
# 在工作台模式下会把 generation 直接打断（例如已删除的 ActionBar.cpp、ps_context）。
# 因此这里显式给出工作台测试集并提前返回，业务测试集只在 NOT PS_WORKBENCH_ONLY 时生效。
if(PS_WORKBENCH_ONLY)
    # MenuId / MenuRegistry / ActionBar。
    add_executable(ps_test_actions test_actions.cpp)
    target_include_directories(ps_test_actions PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal/base/browser/ui
        ${CMAKE_SOURCE_DIR}/src/minimal/platform/actions/common
        ${CMAKE_SOURCE_DIR}/src/minimal/workbench/common)
    target_link_libraries(ps_test_actions PRIVATE ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_actions PROPERTIES AUTOMOC ON)
    add_test(NAME ps_actions COMMAND ps_test_actions)
    set_tests_properties(ps_actions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # ps_commands：when 语法 / 编译缓存 / 上下文覆盖 / 键位冲突。
    add_executable(ps_test_command test_command.cpp)
    target_link_libraries(ps_test_command PRIVATE ps_commands ps_keybinding)
    set_target_properties(ps_test_command PROPERTIES AUTOMOC ON)
    add_test(NAME ps_command COMMAND ps_test_command)

    # 贡献解析：contributes 纯解析，不依赖 contrib/host。
    add_executable(ps_test_contribution_parser test_contribution_parser.cpp)
    target_link_libraries(ps_test_contribution_parser PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
    set_target_properties(ps_test_contribution_parser PROPERTIES AUTOMOC ON)
    add_test(NAME ps_contribution_parser COMMAND ps_test_contribution_parser)

    add_executable(ps_test_instantiation test_instantiation.cpp)
    target_link_libraries(ps_test_instantiation PRIVATE ps_instantiation ps_test_main Qt6::Core)
    set_target_properties(ps_test_instantiation PROPERTIES AUTOMOC OFF)
    ps_doctest_discover_tests(ps_test_instantiation TEST_PREFIX "instantiation.")

    # A0-M7h：五个 platform 服务面契约验收（workspace/environment/notification/dialogs/telemetry）。
    # 自检式自带 main（同 test_workbench_startup），不链 doctest——clang-tidy 增量门禁在
    # PS_BUILD_TESTS=OFF 下看不到 doctest include 路径，避免误报 file-not-found。
    add_executable(ps_test_platform_services test_platform_services.cpp)
    target_link_libraries(ps_test_platform_services PRIVATE
        ps_instantiation ps_workspace ps_environment ps_notification
        ps_dialogs ps_telemetry Qt6::Core)
    set_target_properties(ps_test_platform_services PROPERTIES AUTOMOC OFF)
    add_test(NAME ps_platform_services COMMAND ps_test_platform_services)
    # A0-M7p：IStorageService 契约验收（运行态键值与 settings 分家；自检式同上）。
    add_executable(ps_test_storage_service test_storage_service.cpp)
    target_link_libraries(ps_test_storage_service PRIVATE ps_storage ps_instantiation Qt6::Core)
    set_target_properties(ps_test_storage_service PROPERTIES AUTOMOC OFF)
    add_test(NAME ps_storage COMMAND ps_test_storage_service)

    # 中央区多页签识别：先画布后脚本编辑器（A0-M6c 阻塞项回归）。
    add_executable(ps_test_editor_part test_editor_part.cpp)
    target_link_libraries(ps_test_editor_part PRIVATE ps_workbench_browser ps_workbench_theme Qt6::Widgets Qt6::Core)
    set_target_properties(ps_test_editor_part PROPERTIES AUTOMOC ON)
    add_test(NAME ps_editor_part COMMAND ps_test_editor_part)
    set_tests_properties(ps_editor_part PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 主题服务：IThemeService 实例面 + 全局 QSS 不产第三方选择器。
    add_executable(ps_test_theme_service test_theme_service.cpp)
    target_link_libraries(ps_test_theme_service PRIVATE ps_workbench_theme ps_configuration Qt6::Widgets Qt6::Core)
    set_target_properties(ps_test_theme_service PROPERTIES AUTOMOC ON)
    add_test(NAME ps_theme_service COMMAND ps_test_theme_service)
    set_tests_properties(ps_theme_service PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # WorkbenchStarter::startup 最小验收：组合根在 minimal 内，入口不再手工装配。
    add_executable(ps_test_workbench_startup test_workbench_startup.cpp)
    target_link_libraries(ps_test_workbench_startup PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_workbench_startup PROPERTIES AUTOMOC ON)
    add_test(NAME ps_workbench_startup COMMAND ps_test_workbench_startup)
    set_tests_properties(ps_workbench_startup PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # minimal 可扩展闭环：父服务容器 + 贡献阶段 + hello 扩展激活。
    add_executable(ps_test_workbench_extensions test_workbench_extensions.cpp)
    target_link_libraries(ps_test_workbench_extensions PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views
        ps_contrib_examples_hello Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_workbench_extensions PROPERTIES AUTOMOC ON)
    add_test(NAME ps_workbench_extensions COMMAND ps_test_workbench_extensions)
    set_tests_properties(ps_workbench_extensions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # minimal 工作台基线：壳服务、设置入口、真实 settings 落盘/恢复。
    add_executable(ps_test_minimal_workbench test_minimal_workbench.cpp)
    target_link_libraries(ps_test_minimal_workbench PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        Qt6::Widgets Qt6::Gui Qt6::Core)
    set_target_properties(ps_test_minimal_workbench PROPERTIES AUTOMOC ON)
    add_test(NAME ps_minimal_workbench COMMAND ps_test_minimal_workbench)
    set_tests_properties(ps_minimal_workbench PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # A0-M7h：内置文本编辑器增强（行号 / 缩进 / 括号 / 查找替换 / 高亮选型）。
    add_executable(ps_test_text_editor test_text_editor.cpp)
    target_link_libraries(ps_test_text_editor PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_text_editor PROPERTIES AUTOMOC ON)
    add_test(NAME ps_text_editor COMMAND ps_test_text_editor)
    set_tests_properties(ps_text_editor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # A9h：多视图遗留断言（防抖单次同步、无 createInput 不造副本）。doctest 一个 exe，
    # 用例由 ps_doctest_discover_tests 注册成 case 级 CTest，不为每条用例单独建可执行文件。
    add_executable(ps_test_editor_multiview test_editor_multiview.cpp)
    target_link_libraries(ps_test_editor_multiview PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        ps_test_main Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_editor_multiview PROPERTIES AUTOMOC ON)
    ps_doctest_discover_tests(ps_test_editor_multiview TEST_PREFIX "editor.multiview.")

    # Settings 入口 QTest 最小试点：真实鼠标/键盘事件，独立于 test_minimal_workbench。
    add_executable(ps_test_settings_qtest test_settings_qtest.cpp)
    target_link_libraries(ps_test_settings_qtest PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_settings_qtest PROPERTIES AUTOMOC ON)
    add_test(NAME ps_test_settings_qtest COMMAND ps_test_settings_qtest)
    set_tests_properties(ps_test_settings_qtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # === A0-M7d 原生外部扩展（IKZ621）===
    # fixture 库：最小 native parser 示例 + 缺符号反例（MODULE = 运行时 dlopen，不链接）。
    # 产物名跨平台/跨配置统一为 lib*.so（禁 Debug "d" 后缀、禁平台前缀/后缀差异），
    # 与 checked-in 示例 manifest 的 main 文件名保持一致，CI 全矩阵可复用同一 manifest。
    add_library(ps_fixture_native_sample MODULE native_ext/sample_parser_ext.cpp)
    target_include_directories(ps_fixture_native_sample PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/extensions/common)
    set_target_properties(ps_fixture_native_sample PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    add_library(ps_fixture_native_nosym MODULE native_ext/no_symbol_ext.cpp)
    target_include_directories(ps_fixture_native_nosym PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/extensions/common)
    set_target_properties(ps_fixture_native_nosym PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    # 对抗 fixture：vtable next 自环（评审阻断①回归——宿主必须 fail-closed 而非挂死）。
    add_library(ps_fixture_native_cycle MODULE native_ext/cycle_chain_ext.cpp)
    target_include_directories(ps_fixture_native_cycle PRIVATE
        ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/extensions/common)
    set_target_properties(ps_fixture_native_cycle PROPERTIES
 PREFIX "lib" SUFFIX ".so" DEBUG_POSTFIX "")

    add_executable(ps_test_native_extensions test_native_extensions.cpp)
    target_link_libraries(ps_test_native_extensions PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views Qt6::Core)
    target_compile_definitions(ps_test_native_extensions PRIVATE
        PS_FIXTURE_SAMPLE_LIB="$<TARGET_FILE:ps_fixture_native_sample>"
        PS_FIXTURE_NOSYM_LIB="$<TARGET_FILE:ps_fixture_native_nosym>"
        PS_FIXTURE_CYCLE_LIB="$<TARGET_FILE:ps_fixture_native_cycle>"
        PS_NATIVE_EXT_SAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/native_ext/samples")
    set_target_properties(ps_test_native_extensions PROPERTIES AUTOMOC OFF)
    add_test(NAME ps_native_extensions COMMAND ps_test_native_extensions)

    # 空工作台 / 扩展示例冒烟：offscreen 下启动；warning/critical/fatal 即非零退出。
    if(TARGET plotscope-minimal)
        add_test(NAME plotscope-minimal_smoke COMMAND plotscope-minimal --smoke)
        set_tests_properties(plotscope-minimal_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
    if(TARGET plotscope-minimal-cli)
        add_test(NAME plotscope-minimal-cli_version COMMAND plotscope-minimal-cli --version)
        add_test(NAME plotscope-minimal-cli_help COMMAND plotscope-minimal-cli --help)
    endif()

    # 内置 File Explorer：声明、QFileSystemModel 根、文本打开与无匹配诊断。
    add_executable(ps_test_file_explorer test_file_explorer.cpp)
    target_link_libraries(ps_test_file_explorer PRIVATE
        ps_workbench_browser ps_workbench_theme ps_base_browser ps_actions ps_contributions ps_views ps_configuration
        Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
    set_target_properties(ps_test_file_explorer PROPERTIES AUTOMOC ON)
    add_test(NAME ps_file_explorer COMMAND ps_test_file_explorer)

    # scripting 作为普通 Workbench Contribution：LuaEngine commands 通道 + 沙箱白名单。
    add_executable(ps_test_lua_engine_workbench test_lua_engine_workbench.cpp)
    target_link_libraries(ps_test_lua_engine_workbench PRIVATE ps_contrib_scripting ps_commands Qt6::Core)
    set_target_properties(ps_test_lua_engine_workbench PROPERTIES AUTOMOC ON)
    add_test(NAME ps_lua_engine_workbench COMMAND ps_test_lua_engine_workbench)
    set_tests_properties(ps_lua_engine_workbench PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    set_tests_properties(ps_file_explorer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Windows：工作台测试里 ps_editor_part 链 ps_workbench_browser，需要 ads.dll 与 Qt DLL；
    # 测试目录必须在 return 前也走一遍部署，否则 ctest 直接 0xc0000135。
    ps_deploy_windows_runtime_all()

    return()
endif()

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

# === ps_dataset 独立链接验收（B2）===
# 故意只链 ps_dataset + Qt6::Core，不链 ps_context / host / module / extension。
# 任何 Dataset 对 core 业务类型的反向依赖都会在此链接失败。
add_executable(ps_test_dataset_standalone test_dataset_standalone.cpp)
target_link_libraries(ps_test_dataset_standalone PRIVATE ps_dataset Qt6::Core)
set_target_properties(ps_test_dataset_standalone PROPERTIES AUTOMOC ON)
add_test(NAME ps_dataset_standalone COMMAND ps_test_dataset_standalone)

# === M4 第 2 笔验收：MenuId / MenuRegistry / ActionBar ===
add_executable(ps_test_actions test_actions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/browser/actions/ActionBar.cpp)
target_include_directories(ps_test_actions PRIVATE ${CMAKE_SOURCE_DIR}/src/minimal/workbench/browser)
target_link_libraries(ps_test_actions PRIVATE ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_actions PROPERTIES AUTOMOC ON)
add_test(NAME ps_actions COMMAND ps_test_actions)
set_tests_properties(ps_actions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_parser_catalog）
add_executable(ps_test_parser_catalog test_parser_catalog.cpp)
# 需要真实解析器自注册进注册表：link OBJECT 库带进 CsvParser 等内置解析器 TU。
target_link_libraries(ps_test_parser_catalog PRIVATE ps_context ps_toolbox_common Qt6::Core)
set_target_properties(ps_test_parser_catalog PROPERTIES AUTOMOC ON)
add_test(NAME ps_parser_catalog COMMAND ps_test_parser_catalog)

endif()

add_executable(ps_test_persistent_state test_persistent_state.cpp)
target_link_libraries(ps_test_persistent_state PRIVATE ps_context Qt6::Core)
set_target_properties(ps_test_persistent_state PROPERTIES AUTOMOC ON)
add_test(NAME ps_persistent_state COMMAND ps_test_persistent_state)

# === DataTableModel 验收（2.2.2）：懒加载分页 + 百万行 <100ms ===
# 只链 ps_data_tablemodel + ps_dataset + Qt Core；模型碰 Widgets 即编译失败。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_data_table）
add_executable(ps_test_data_table test_data_table.cpp)
target_link_libraries(ps_test_data_table PRIVATE ps_data_tablemodel ps_dataset Qt6::Core)
set_target_properties(ps_test_data_table PROPERTIES AUTOMOC ON)
add_test(NAME ps_data_table COMMAND ps_test_data_table)

# === ps_command 验收（IKXGYH 基线 13）：when 白名单语法 / 编译缓存 / 三层作用域 / 键位冲突 ===

endif()
add_executable(ps_test_command test_command.cpp)
target_link_libraries(ps_test_command PRIVATE ps_commands ps_keybinding)
set_target_properties(ps_test_command PROPERTIES AUTOMOC ON)
add_test(NAME ps_command COMMAND ps_test_command)

# === ps_actions ps_contributions ps_views 独立链接验收（B3）===
# 故意只链 ps_actions ps_contributions ps_views + Qt6::Core，不链 ps_context / host / module。
# 任何注册表核对 core 业务类型/QWidget/Rust 的反向依赖都会在此编译或链接失败。
add_executable(ps_test_registry_standalone test_registry_standalone.cpp)
target_link_libraries(ps_test_registry_standalone PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_registry_standalone PROPERTIES AUTOMOC ON)
add_test(NAME ps_registry_standalone COMMAND ps_test_registry_standalone)

# A8b-M1 贡献解析：只链 ps_actions ps_contributions ps_views + Qt6::Core，纯解析无副作用。
add_executable(ps_test_contribution_parser test_contribution_parser.cpp)
target_link_libraries(ps_test_contribution_parser PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_contribution_parser PROPERTIES AUTOMOC ON)
add_test(NAME ps_contribution_parser COMMAND ps_test_contribution_parser)

# A8b-M1 扩展注册表的 contributes 属性面：mount/unmount/owner 索引/整批撤回，只链 ps_actions ps_contributions ps_views。
add_executable(ps_test_extension_contributions test_extension_contributions.cpp)
target_link_libraries(ps_test_extension_contributions PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_extension_contributions PROPERTIES AUTOMOC ON)
add_test(NAME ps_extension_contributions COMMAND ps_test_extension_contributions)

# IConfigurationService：分层合并 / reset 单键 / unmount 残留诊断。
# 链 ps_assembly（adapter 头文件内联）+ Qt6::Core；SettingsStore 内存态，不碰 GUI。
add_executable(ps_test_configuration_service test_configuration_service.cpp)
target_link_libraries(ps_test_configuration_service PRIVATE ps_assembly Qt6::Core)
set_target_properties(ps_test_configuration_service PROPERTIES AUTOMOC ON)
add_test(NAME ps_configuration_service COMMAND ps_test_configuration_service)

# A8b-M1 扩展扫描：扫目录读 manifest.json，只登记 contributes，不链 GUI/toolbox。
add_executable(ps_test_extension_scanner test_extension_scanner.cpp)
target_link_libraries(ps_test_extension_scanner PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_extension_scanner PROPERTIES AUTOMOC ON)
add_test(NAME ps_extension_scanner COMMAND ps_test_extension_scanner)

# A8b-M2 视图注册表：视图声明 + registerViewProvider + unmount 整批撤，只链 ps_actions ps_contributions ps_views。
add_executable(ps_test_view_registry test_view_registry.cpp)
target_link_libraries(ps_test_view_registry PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_view_registry PROPERTIES AUTOMOC ON)
add_test(NAME ps_view_registry COMMAND ps_test_view_registry)

# A8b-M2 契约面：ISubscriptions/SubscriptionBag（补建 M1 e0 欠账接口）。
add_executable(ps_test_subscriptions test_subscriptions.cpp)
target_link_libraries(ps_test_subscriptions PRIVATE ps_workbench_common Qt6::Core)
set_target_properties(ps_test_subscriptions PROPERTIES AUTOMOC ON)
add_test(NAME ps_subscriptions COMMAND ps_test_subscriptions)

# 验收 4：面板引用启动期校验（A2d 第②步后两源：Activity panelTypes+centralPanel /
# 产品 defaultPanels）；负向用例故意声明不存在的面板类型，断言校验器真的报错。
add_executable(ps_test_panel_ref test_panel_ref.cpp)
target_link_libraries(ps_test_panel_ref PRIVATE ps_product Qt6::Core)
set_target_properties(ps_test_panel_ref PROPERTIES AUTOMOC ON)
add_test(NAME ps_panel_ref COMMAND ps_test_panel_ref)

# 意图契约独立验收：只链 ps_intent + foundation + Qt Core，不链 ps_context。
add_executable(ps_test_intent_standalone test_intent_standalone.cpp)
target_link_libraries(ps_test_intent_standalone PRIVATE ps_intent ps_foundation Qt6::Core)
set_target_properties(ps_test_intent_standalone PROPERTIES AUTOMOC ON)
add_test(NAME ps_intent_standalone COMMAND ps_test_intent_standalone)

# schema 契约独立验收：只链 ps_uischema + foundation + Qt Core（headless，不拉 Widgets）。
add_executable(ps_test_uischema_standalone test_uischema_standalone.cpp)
target_link_libraries(ps_test_uischema_standalone PRIVATE ps_uischema ps_foundation Qt6::Core)
set_target_properties(ps_test_uischema_standalone PROPERTIES AUTOMOC ON)
add_test(NAME ps_uischema_standalone COMMAND ps_test_uischema_standalone)

# TransformParam -> ParamSpec 适配链路验收（headless，链 core 但不拉 GUI）。
add_executable(ps_test_transform_adapter test_transform_adapter.cpp)
target_link_libraries(ps_test_transform_adapter PRIVATE ps_context ps_uischema Qt6::Core)
set_target_properties(ps_test_transform_adapter PROPERTIES AUTOMOC ON)
add_test(NAME ps_transform_adapter COMMAND ps_test_transform_adapter)

# B8-a：Lua 脚本库 describe() 加载器验收（headless，链 script 模块 + core + foundation）。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_lua_script_library）
add_executable(ps_test_lua_script_library test_lua_script_library.cpp)
target_link_libraries(ps_test_lua_script_library PRIVATE
    ps_contrib_scripting ps_context ps_uischema ps_foundation Qt6::Core)
set_target_properties(ps_test_lua_script_library PROPERTIES AUTOMOC ON)
add_test(NAME ps_lua_script_library COMMAND ps_test_lua_script_library)

# M2.1：LuaEngine REPL 求值 + 输出 sink 验收（headless）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_lua_engine）
add_executable(ps_test_lua_engine test_lua_engine.cpp)
target_link_libraries(ps_test_lua_engine PRIVATE
    ps_contrib_scripting ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_lua_engine PROPERTIES AUTOMOC ON)
add_test(NAME ps_lua_engine COMMAND ps_test_lua_engine)

# 有状态 Lua 过滤器引擎验收（headless，对齐 PJ4 FilterClass 契约）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_filter_engine）
add_executable(ps_test_filter_engine test_filter_engine.cpp)
target_link_libraries(ps_test_filter_engine PRIVATE
    ps_contrib_scripting ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_filter_engine PROPERTIES AUTOMOC ON)
add_test(NAME ps_filter_engine COMMAND ps_test_filter_engine)

# 内置过滤器库 golden 验收（12 个 bundled Luau 过滤器，对齐 PJ4 builtin_golden_test）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_filter_catalogue）
add_executable(ps_test_filter_catalogue test_filter_catalogue.cpp)
target_link_libraries(ps_test_filter_catalogue PRIVATE
    ps_contrib_scripting ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_filter_catalogue PROPERTIES AUTOMOC ON)
add_test(NAME ps_filter_catalogue COMMAND ps_test_filter_catalogue)

# Marker 规则引擎 golden 验收（对齐 PJ4 marker_engine_test.cpp 的 DSL 语义）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_marker_engine）
add_executable(ps_test_marker_engine test_marker_engine.cpp)
target_link_libraries(ps_test_marker_engine PRIVATE
    ps_contrib_scripting ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_marker_engine PROPERTIES AUTOMOC ON)
add_test(NAME ps_marker_engine COMMAND ps_test_marker_engine)

# M2.6 Python 子进程桥（headless）：eval/崩溃隔离/超时强杀/shm 基准/写回 v2。
# 依赖宿主 python3 + numpy（找不到解释器时 status 明确报错，属环境问题非代码缺陷）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_python）
add_executable(ps_test_python test_python.cpp)
target_include_directories(ps_test_python PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_python PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    # ps_app 已包含 App.cpp 且只编译一次；这里只链接，不再重复吃源码
    ps_app ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_python PROPERTIES AUTOMOC ON)
add_test(NAME ps_python COMMAND ps_test_python)

# M2.4 批量处理验收（headless，走真实执行路径）：
# data.batch.run 失败明细 + 进度广播 + 分片边界取消 + keep 保留。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_batch）
add_executable(ps_test_batch test_batch.cpp)
target_include_directories(ps_test_batch PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_batch PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_app ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_batch PROPERTIES AUTOMOC ON)
add_test(NAME ps_batch COMMAND ps_test_batch)

# M2.8：RegistryNode/RegistryTree 机制验收（上树/摘树/kind 查找/信号/树隔离）
# + diag.registries 意图验收（真实执行路径：App 装配 + dispatchViewAction）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_registry_node）
add_executable(ps_test_registry_node test_registry_node.cpp)
target_include_directories(ps_test_registry_node PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_registry_node PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_actions ps_contributions ps_views ps_app ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_registry_node PROPERTIES AUTOMOC ON)
add_test(NAME ps_actions ps_contributions ps_views_node COMMAND ps_test_registry_node)

# 状态视图 golden 验收（对齐 PJ4 StateColors/StateSeriesAdapter/StateTransitionsView）。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_state_view）
add_executable(ps_test_state_view test_state_view.cpp)
target_link_libraries(ps_test_state_view PRIVATE
    fastplot Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_state_view PROPERTIES AUTOMOC ON)
add_test(NAME ps_state_view COMMAND ps_test_state_view)
set_tests_properties(ps_state_view PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# B8-b：TransformField 输入控件输出契约验收（offscreen GUI，链 gui_transform + core）。

endif()
add_executable(ps_test_transform_field test_transform_field.cpp)
target_link_libraries(ps_test_transform_field PRIVATE
    ps_widgets ps_context ps_uischema_widgets Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_transform_field PROPERTIES AUTOMOC ON)
add_test(NAME ps_transform_field COMMAND ps_test_transform_field)
set_tests_properties(ps_transform_field PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === 协议逻辑资产（顺序段协议解码内核平移）===
# 纯逻辑测试：只依赖 ps_protocol + Qt Core，headless。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_protocol）
add_executable(ps_test_protocol test_protocol.cpp)
target_link_libraries(ps_test_protocol PRIVATE
    ps_protocol ps_toolbox_common ps_host ps_context ps_recording Qt6::Core)
target_compile_definitions(ps_test_protocol PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_protocol PROPERTIES AUTOMOC ON)
add_test(NAME ps_protocol COMMAND ps_test_protocol)
# 含性能断言（设计 §9.7 第1条：单轮解析 ≤ 5ms）。该断言度量的是单轮最坏耗时，
# 与并行调度强相关：-j4 下其他测试抢 CPU 时最坏轮次会被拉长到 5ms 以上而误红
# （CI 首次门禁即此现象）。用 RUN_SERIAL 让它在独占 CPU 下跑，保住断言不放宽。
set_tests_properties(ps_protocol PROPERTIES RUN_SERIAL TRUE)

# === 协议模块意图面（ng/modules/protocol 建立在 ps_protocol 之上）===
# headless：只链模块 + 库 + foundation，不拉 Widgets。
# 覆盖 4 个 op 的正常/拒绝双路：op 认领、validate 分阶段、preview 双入口、模板库往返。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_protocol_module）
add_executable(ps_test_protocol_module test_protocol_module.cpp)
target_link_libraries(ps_test_protocol_module PRIVATE
    ps_contrib_protocol ps_protocol ps_host ps_context ps_foundation Qt6::Core)
set_target_properties(ps_test_protocol_module PROPERTIES AUTOMOC ON)
add_test(NAME ps_protocol_module COMMAND ps_test_protocol_module)

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_architecture）
add_executable(ps_test_architecture test_architecture.cpp)
target_include_directories(ps_test_architecture PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
# OBJECT 库必须显式链接：模块/知识包靠 TU 静态对象自注册。
target_link_libraries(ps_test_architecture PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_app ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_architecture PROPERTIES AUTOMOC ON)
# D18a 归属断言需要源码根（ctest 的 cwd 是 build 目录，__FILE__ 不可靠）。
target_compile_definitions(ps_test_architecture PRIVATE PS_TEST_SRC_ROOT="${CMAKE_SOURCE_DIR}")
add_test(NAME ps_architecture COMMAND ps_test_architecture)

# === 统一变换 / Selection / 能力防错契约（headless）===
# 链 ps_contrib_scripting 触发 TransformEvaluator 注入；表达式走 Rust，Lua 走 C++。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_transform）
add_executable(ps_test_transform test_transform.cpp)
target_include_directories(ps_test_transform PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_transform PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_app ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_transform PROPERTIES AUTOMOC ON)
add_test(NAME ps_transform COMMAND ps_test_transform)

# === GUI 契约测试 ===
# 独立可执行文件：GUI 依赖 Qt Widgets，与 headless 测试分开，
# 保证 headless（CLI）构建不被 Widgets 污染。

# UI 自动化驱动工具（offscreen 截图 + Qt 事件注入）。不是 ctest 用例：
# 由人工/脚本带 JSON 步骤文件运行，用法见 docs/develop/testing.md。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_ui_driver）
add_executable(ps_ui_driver ui_driver.cpp)
target_include_directories(ps_ui_driver PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_ui_driver PRIVATE
    ps_workbench_browser ps_workbench_theme ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_report ps_contrib_report_gui ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_toolbox_automotive_gui
    ps_app ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core Qt6::Test)
set_target_properties(ps_ui_driver PROPERTIES AUTOMOC ON)

# === 工作台基线契约（Step 1）：不链任何业务模块/工具箱 ===
# 装配清单里一个业务目标都不出现；工作台若偷偷依赖业务，本目标编译即失败。

endif()
# === 模块段（Step 2 第 1 个）：工作台 + data 模块 ===
# 只链 data 模块与公共解析器；plot/script/protocol/analysis/report 的段归它们自己的文件，
# 这条目标里出现它们就说明段越界了（横向依赖会在链接期暴露）。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_gui_data）
add_executable(ps_test_gui_data test_gui_data.cpp)
target_include_directories(ps_test_gui_data PRIVATE
    ${CMAKE_SOURCE_DIR}/src/product/core
    ${CMAKE_SOURCE_DIR}/src/product/assembly/include)
target_compile_definitions(ps_test_gui_data PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
target_link_libraries(ps_test_gui_data PRIVATE
    ps_workbench_browser ps_workbench_theme ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_toolbox_common
    ps_app ps_assembly ps_host ps_context ps_command ps_actions ps_contributions ps_views
    Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_gui_data PROPERTIES AUTOMOC ON)
add_test(NAME ps_gui_data COMMAND ps_test_gui_data)
set_tests_properties(ps_gui_data PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_gui）
add_executable(ps_test_gui test_gui.cpp)
target_include_directories(ps_test_gui PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
# 领域面板的呈现层：领域面板的 QWidget 实现按设计只在 GUI 侧链接。
# 测试要验证"描述 + 实现共用一张工厂表"，就必须像真正的 GUI 一样链接它；
# headless 测试（ps_test_architecture）故意不链，借此守住 CLI 的 headless 纯净。
target_link_libraries(ps_test_gui PRIVATE
    ps_workbench_browser
    # 主题库：OBJECT 库之间不传播目标文件，必须显式链进可执行文件。
    ps_workbench_theme
    ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_report ps_contrib_report_gui ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    # 领域面板呈现层（OBJECT 库）：自注册 TU 必须显式链接进来。
    ps_toolbox_automotive_gui
    ps_app ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
# 测试数据目录：仓库根 tests/fixture（ng 自带 fixture 会重复同一批样本）。
# 数据源面板的契约测试必须走**真实加载路径**（data.load 意图），
# 因为"数据集归属哪个源"只有走摄取管道才会产生——直接往仓库塞数据集测不到。
target_compile_definitions(ps_test_gui PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_gui PROPERTIES AUTOMOC ON)
# offscreen 平台插件：无显示环境（CI）也能跑。
add_test(NAME ps_workbench_browser COMMAND ps_test_gui)
set_tests_properties(ps_workbench_browser PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# A8b-M1 e2e cmd-ext：内置扩展一条命令 → 命令面板接线 → 执行成功 → 卸载撤回。
# 不构造完整 MainWindow，走 gui_main 同款 binder 装配；不链业务模块（空工作台底座即可跑）。

endif()
add_executable(ps_test_cmd_ext e2e/cmd-ext/test_cmd_ext.cpp)
target_include_directories(ps_test_cmd_ext PRIVATE
    ${CMAKE_SOURCE_DIR}/src/product/core
    ${CMAKE_SOURCE_DIR}/src/product/assembly/include)
target_link_libraries(ps_test_cmd_ext PRIVATE
    ps_workbench_browser ps_workbench_theme ps_widgets
    ps_app ps_assembly ps_host ps_context ps_command ps_base_browser ps_actions ps_contributions ps_views Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_cmd_ext PROPERTIES AUTOMOC ON)
# 测试要知道自己跑在哪种构建里：工作台模式下 workbench.action.openSettings 一类链路
# 依赖业务模块（settings）提供的 handler，整段不适用。
if(PS_WORKBENCH_ONLY)
    target_compile_definitions(ps_test_cmd_ext PRIVATE PS_WORKBENCH_ONLY=1)
endif()
add_test(NAME ps_cmd_ext COMMAND ps_test_cmd_ext)
set_tests_properties(ps_cmd_ext PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === 新架构契约测试（Source 多数据源 + Parser SPI）===
# 独立可执行文件：只依赖 core + 扩展里的解析器，不需要 GUI。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_pipeline）
add_executable(ps_test_pipeline test_pipeline.cpp)
target_include_directories(ps_test_pipeline PRIVATE
    ${CMAKE_SOURCE_DIR}/src/toolbox/common)
target_compile_definitions(ps_test_pipeline PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
target_link_libraries(ps_test_pipeline PRIVATE
    ps_recording
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_host ps_context ps_recording Qt6::Core)
set_target_properties(ps_test_pipeline PROPERTIES AUTOMOC ON)
add_test(NAME ps_pipeline COMMAND ps_test_pipeline)

# === fastplot 绘图库契约测试 ===
# 与 ps_test_gui 同理：Widgets 侧测试单独成可执行文件，offscreen 下跑。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_test）
add_executable(fastplot_test test_fastplot.cpp)
target_link_libraries(fastplot_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(fastplot_test PROPERTIES AUTOMOC ON)
add_test(NAME fastplot COMMAND fastplot_test)
set_tests_properties(fastplot PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === fastplot 术语对齐（Figure/Axes/Line/Bar + artist 模型）===

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_api_test）
add_executable(fastplot_api_test test_fastplot_api.cpp)
target_link_libraries(fastplot_api_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(fastplot_api_test PROPERTIES AUTOMOC ON)
add_test(NAME fastplot_api COMMAND fastplot_api_test)
set_tests_properties(fastplot_api PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === fastplot × ng 集成测试（真实 ULog → 内核 LOD → 绘制）===
# 这是"库能被 ng 直接调用"的可执行证明：链接 core + 扩展解析器，不碰老 src。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_dataset_test）
add_executable(fastplot_dataset_test test_fastplot_dataset.cpp)
# fixture 路径由 CMake 注入（随仓库走，不写死机器路径）
target_compile_definitions(fastplot_dataset_test PRIVATE
    PS_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
target_link_libraries(fastplot_dataset_test PRIVATE
    fastplot
    ps_recording
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(fastplot_dataset_test PROPERTIES AUTOMOC ON)
add_test(NAME fastplot_dataset COMMAND fastplot_dataset_test)
set_tests_properties(fastplot_dataset PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === fastplot 仪表族（P5）：六个部件各画各的，互不认识 ===

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（fastplot_instruments_test）
add_executable(fastplot_instruments_test test_fastplot_instruments.cpp)
target_link_libraries(fastplot_instruments_test PRIVATE fastplot Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(fastplot_instruments_test PROPERTIES AUTOMOC ON)
add_test(NAME fastplot_instruments COMMAND fastplot_instruments_test)
set_tests_properties(fastplot_instruments PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === plot.instrument 意图 + 仪表视图（P5 接进 ng）===

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_instrument）
add_executable(ps_test_instrument test_instrument.cpp)
target_include_directories(ps_test_instrument PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
# fixture 路径由 CMake 注入（随仓库走，不写死机器路径）
target_compile_definitions(ps_test_instrument PRIVATE
    PS_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
target_link_libraries(ps_test_instrument PRIVATE
    ps_workbench_browser
    # 主题库：OBJECT 库之间不传播目标文件，必须显式链进可执行文件。
    ps_workbench_theme
    ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_report ps_contrib_report_gui ps_contrib_workspace
    ps_recording
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_app ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_test_instrument PROPERTIES AUTOMOC ON)
add_test(NAME ps_instrument COMMAND ps_test_instrument)
set_tests_properties(ps_instrument PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# === 画布导出 / 视图状态 / 图例（P6：库能力接进 ng 视图层）===

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_plot_io）
add_executable(ps_test_plot_io test_plot_io.cpp)
target_include_directories(ps_test_plot_io PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_plot_io PRIVATE
    ps_workbench_browser
    # 主题库：OBJECT 库之间不传播目标文件，必须显式链进可执行文件。
    ps_workbench_theme
    ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_report ps_contrib_report_gui ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_recording
    ps_app ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
target_compile_definitions(ps_test_plot_io PRIVATE PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_plot_io PROPERTIES AUTOMOC ON)
add_test(NAME ps_plot_io COMMAND ps_test_plot_io)
set_tests_properties(ps_plot_io PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Windows：把 ads.dll 拷到本目录各可执行目标旁边，构建完即可直接运行/跑测试。
ps_deploy_windows_runtime_all()


# === MCP stdio 桥契约测试 ===
# 直接调 mcp_bridge.cpp 的纯函数 handleRequest（不经 stdin/stdout）。
# 覆盖 initialize/ping/tools/list schema 转换/tools/call 正常与 isError/未知 method/
# notification 静默/错误响应构造；同时验证 #215 的 read_series 工具在目录里。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_mcp_bridge）
add_executable(ps_test_mcp_bridge test_mcp_bridge.cpp)
target_include_directories(ps_test_mcp_bridge PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core ${CMAKE_SOURCE_DIR}/src/product/mcp)
# App.cpp 与 mcp_bridge.cpp 都已在 ps_app 里（各自只编一次），链接即可
target_link_libraries(ps_test_mcp_bridge PRIVATE
    ps_contrib_dataset ps_contrib_plot ps_contrib_scripting ps_contrib_protocol ps_contrib_analysis ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_app ps_host ps_context ps_recording Qt6::Core)
target_compile_definitions(ps_test_mcp_bridge PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_mcp_bridge PROPERTIES AUTOMOC ON)
add_test(NAME ps_mcp_bridge COMMAND ps_test_mcp_bridge)

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_live_udp）
add_executable(ps_test_live_udp test_live_udp.cpp)
target_include_directories(ps_test_live_udp PRIVATE ${CMAKE_SOURCE_DIR}/src/product/core)
target_link_libraries(ps_test_live_udp PRIVATE
    ps_workbench_browser ps_workbench_theme ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_report ps_contrib_report_gui ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_toolbox_automotive_gui
    ps_app ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
# libutil 提供 pty.h 的 openpty，只有 Linux 有；Windows 侧该用例的 pty 分支已被 #ifdef 排除。
if(UNIX)
    target_link_libraries(ps_test_live_udp PRIVATE util)
endif()
set_target_properties(ps_test_live_udp PROPERTIES AUTOMOC ON)
add_test(NAME ps_test_live_udp COMMAND ps_test_live_udp)

# 报告模板贡献独立验收（M2.3 2.3.1）：只链 ps_actions ps_contributions ps_views + Qt Core，headless。

endif()
add_executable(ps_test_report_template test_report_template.cpp)
target_link_libraries(ps_test_report_template PRIVATE ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_test_report_template PROPERTIES AUTOMOC ON)
add_test(NAME ps_report_template COMMAND ps_test_report_template)

# MDF 4.x 解析器（T6.1）：SPI 直连验收，headless；fixture 用 ##DZ 压缩文件。
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_mdf_parser）
add_executable(ps_test_mdf_parser test_mdf_parser.cpp)
target_link_libraries(ps_test_mdf_parser PRIVATE ps_parser_mdf ps_parser_rosbag2 Qt6::Core ${PS_TEST_ZLIB})
target_compile_definitions(ps_test_mdf_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_mdf_parser PROPERTIES AUTOMOC ON)
add_test(NAME ps_mdf_parser COMMAND ps_test_mdf_parser)

# ROS2 bag 解析器（T6.2）：SPI 直连验收，headless；fixture 由 make_rosbag2_demo.py 生成。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_rosbag2_parser）
add_executable(ps_test_rosbag2_parser test_rosbag2_parser.cpp)
target_link_libraries(ps_test_rosbag2_parser PRIVATE ps_parser_rosbag2 Qt6::Core ${PS_TEST_SQLITE})
target_compile_definitions(ps_test_rosbag2_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_rosbag2_parser PROPERTIES AUTOMOC ON)
add_test(NAME ps_rosbag2_parser COMMAND ps_test_rosbag2_parser)

# Vector BLF 解析器（T6.3）：SPI 直连验收，headless；fixture 为仓库内 demo_can.blf。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_blf_parser）
add_executable(ps_test_blf_parser test_blf_parser.cpp)
target_link_libraries(ps_test_blf_parser PRIVATE ps_parser_blf Qt6::Core ${PS_TEST_ZLIB})
target_compile_definitions(ps_test_blf_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_blf_parser PROPERTIES AUTOMOC ON)
add_test(NAME ps_blf_parser COMMAND ps_test_blf_parser)

# ArduPilot DataFlash（apbin）解析器（T6.3）：SPI 直连验收，headless；fixture 为 demo_apbin.bin。

endif()
if(NOT PS_WORKBENCH_ONLY) # 业务测试：工作台模式下不建（ps_test_apbin_parser）
add_executable(ps_test_apbin_parser test_apbin_parser.cpp)
target_link_libraries(ps_test_apbin_parser PRIVATE ps_parser_apbin Qt6::Core)
target_compile_definitions(ps_test_apbin_parser PRIVATE
    PS_TEST_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixture")
set_target_properties(ps_test_apbin_parser PROPERTIES AUTOMOC ON)
add_test(NAME ps_apbin_parser COMMAND ps_test_apbin_parser)

# Arrow 导入导出通道（S6）：标准 nanoarrow IPC reader 消费 + 时间归一 + null 往返，headless。

endif()
add_executable(ps_test_arrow test_arrow.cpp)
target_link_libraries(ps_test_arrow PRIVATE ps_arrow ps_dataset ps_nanoarrow Qt6::Core)
set_target_properties(ps_test_arrow PROPERTIES AUTOMOC ON)
add_test(NAME ps_arrow COMMAND ps_test_arrow)

# 状态栏登记处（验收 7）：headless，纯数据，不链 Widgets。
add_executable(ps_test_status_hub test_status_hub.cpp)
target_link_libraries(ps_test_status_hub PRIVATE ps_context Qt6::Core Qt6::Test)
set_target_properties(ps_test_status_hub PROPERTIES AUTOMOC ON)
add_test(NAME ps_status_hub COMMAND ps_test_status_hub)

# ps_instantiation 独立验收（IKXUTD A1b §1.1）：注册/类型安全取用/同 id 拒绝/倒序撤。
add_executable(ps_test_instantiation test_instantiation.cpp)
target_link_libraries(ps_test_instantiation PRIVATE ps_instantiation ps_test_main Qt6::Core)
set_target_properties(ps_test_instantiation PROPERTIES AUTOMOC OFF)
ps_doctest_discover_tests(ps_test_instantiation TEST_PREFIX "instantiation.")

# ps_workbench_common 契约验收（IKXUTD A1b §1.3）：接口可编译 + NullWindow 全 no-op + Subscription。
add_executable(ps_test_workbench_contracts test_workbench_contracts.cpp)
target_link_libraries(ps_test_workbench_contracts PRIVATE ps_workbench_common Qt6::Core)
set_target_properties(ps_test_workbench_contracts PROPERTIES AUTOMOC OFF)
add_test(NAME ps_workbench_contracts COMMAND ps_test_workbench_contracts)

# —— GUI 类测试串行化（抖动治理）——
# 这批用例各自要起完整 QApplication + MainWindow + dock 布局，在 offscreen 平台上还会
# 共用平台插件与字体缓存的全局状态。CI 用 ctest -j$(nproc)，4 核上十几个这类进程一起
# 起来会争 CPU/内存与这些共享资源：ps_workbench_browser 出现过「同一提交一次 SEGFAULT、重跑即过」的
# 抖动。RESOURCE_LOCK 只让持锁者之间互斥，纯逻辑测试照常并行，总时长几乎不变。
set(_ps_gui_tests
    ps_state_view
    ps_transform_field
    ps_workbench_browser
    ps_cmd_ext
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
# ps_deploy_windows_runtime_all()，但 tests 目录此前没有——CI 在 Windows 上跑 ctest 时
# 可执行找不到 ads.dll 会直接 0xc0000135（STATUS_DLL_NOT_FOUND），只能手工往 PATH 塞目录。
# 现在 Windows 腿要真跑测试，这条必须补上。非 Windows 平台函数直接空转。
ps_deploy_windows_runtime_all()
