# 最小工作台 plotscope-minimal（契约 §19/§20，验收 6/18/19/20）。
#
# 链接面只许：ps_gui + libs 层 + Qt Widgets。任何业务 target（模块/扩展/解析）都不许
# 出现——护栏 ps_guard_shell_links 与 ps_gui 共用同一道，configure 期硬拦。

option(PS_BUILD_MINIMAL "构建最小工作台 plotscope-minimal（零模块第二产品）" ON)

if(PS_BUILD_MINIMAL)
    add_executable(plotscope-minimal electron-browser/workbench/gui_main.cpp)

    target_link_libraries(plotscope-minimal PRIVATE ps_minimal ps_gui ps_gui_theme ps_base_browser)
    set_target_properties(plotscope-minimal PROPERTIES AUTOMOC ON CXX_STANDARD 17)

    include(${CMAKE_SOURCE_DIR}/cmake/WorkbenchLinkGuard.cmake)
    ps_guard_shell_links(plotscope-minimal)
    # 验收 20：闭包层面也断言一次（直接面已由 ps_guard_shell_links 拦住，
    # 这里防 libs 层某个 INTERFACE 把 ps_contrib_* 传递进来）。
    ps_guard_closure_has_no_business(plotscope-minimal)

    # 空工作台同样是 Qt 可执行文件：只拷 ads.dll 不够，Qt DLL 缺一个就是 0xc0000135。
    # 与完整产品走同一套部署，ctest 的 plotscope-minimal_smoke 才不依赖外部 PATH。
    ps_deploy_windows_runtime(plotscope-minimal)
    ps_deploy_windows_qt(plotscope-minimal)
endif()

option(PS_BUILD_MINIMAL_CLI "构建 minimal headless CLI plotscope-minimal-cli" ON)

if(PS_BUILD_MINIMAL_CLI)
    add_executable(plotscope-minimal-cli
        node/cli_main.cpp
        node/CliArgs.cpp
        node/CliProcessMain.cpp
    )
    target_include_directories(plotscope-minimal-cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/node)
    target_link_libraries(plotscope-minimal-cli PRIVATE Qt6::Core)
    target_compile_definitions(plotscope-minimal-cli PRIVATE PS_VERSION="${PS_VERSION}")
    set_target_properties(plotscope-minimal-cli PROPERTIES CXX_STANDARD 17)

    ps_deploy_windows_runtime(plotscope-minimal-cli)
    ps_deploy_windows_qt(plotscope-minimal-cli)
endif()
