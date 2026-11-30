# 最小工作台 plotscope-minimal（契约 §19/§20，验收 6/18/19/20）。
#
# 链接面只许：ps_gui + libs 层 + Qt Widgets。任何业务 target（模块/扩展/解析）
# 都不许出现——护栏 ps_guard_shell_links 与 ps_gui 共用同一道，
# configure 期硬拦。本目标与完整产品 plotscope-gui 在同一 build 目录共存。

option(PS_BUILD_MINIMAL "构建最小工作台 plotscope-minimal（零模块第二产品）" ON)

if(PS_BUILD_MINIMAL)
    add_executable(plotscope-minimal minimal_main.cpp)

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

option(PS_BUILD_HELLO_DEMO "构建 minimal 扩展示例 plotscope-hello" ON)

if(PS_BUILD_HELLO_DEMO)
    add_executable(plotscope-hello hello_main.cpp)
    target_link_libraries(plotscope-hello PRIVATE ps_minimal ps_gui ps_gui_theme ps_base_browser ps_contrib_examples_hello)
    set_target_properties(plotscope-hello PROPERTIES AUTOMOC ON CXX_STANDARD 17)

    ps_deploy_windows_runtime(plotscope-hello)
    ps_deploy_windows_qt(plotscope-hello)
endif()
