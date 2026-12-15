# 最小工作台 plotscope-minimal（契约 §19/§20，验收 6/18/19/20）。
#
# 链接面只许：ps_workbench_browser + libs 层 + Qt Widgets。任何业务 target（模块/扩展/解析）都不许
# 出现——护栏 ps_guard_shell_links 与 ps_workbench_browser 共用同一道，configure 期硬拦。
#
# 命令行对位 VSCode cli.ts：GUI 与 headless CLI 共用同一份解析（parseCliArgs）与进程诊断
# （ps_cli_core），四个产物命令集天然一致；差异只在链接面（是否带 contrib）与是否建 GUI。

option(PS_BUILD_MINIMAL "构建最小工作台 plotscope-minimal（零模块第二产品）" ON)

# ps_cli_core —— GUI 与 CLI 共用的命令行解析层 + 进程诊断（对位 VSCode
# argvHelper/OPTIONS + cliProcessMain）。纯 Core，不建 QApplication、不起窗口。
add_library(ps_cli_core STATIC
    node/cliArgs.cpp
    node/cliArgs.h
    node/cliProcessMain.cpp
    node/cliProcessMain.h
)
target_include_directories(ps_cli_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/node
    ${CMAKE_SOURCE_DIR}/src/minimal
)
target_link_libraries(ps_cli_core PUBLIC ps_contributions ps_environment Qt6::Core)
target_compile_features(ps_cli_core PUBLIC cxx_std_17)

# ps_headless_services —— headless command 入口的纯 Core service 装配（initHeadlessServices）。
# 独立成库：只有带 contrib 的 CLI/产品目标链它（它们已链 commands/log/environment/workspace 等 service 库）；
# 零业务壳 plotscope-minimal(-cli) 不链，保持链接面纯净。与 GUI 的 registerWorkbenchServices 分开，
# 避免把 Statusbar/Theme/Workbench 等 GUI 符号拖进 headless 入口。
add_library(ps_headless_services STATIC
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/workbench.services.main.cpp
)
target_include_directories(ps_headless_services PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_headless_services PUBLIC
    ps_foundation ps_instantiation ps_contributions
    Qt6::Core)
target_compile_features(ps_headless_services PUBLIC cxx_std_17)

# ps_add_cli_target —— 两个 headless CLI 产物共用同一份 cli.cpp 入口，
# 只靠 PS_PRODUCT_NAME 区分身份；contrib 差异由调用方追加链接。
# 用 CMAKE_SOURCE_DIR 绝对定位（function 内 CMAKE_CURRENT_LIST_DIR 指向调用处，不能用）。
function(ps_add_cli_target _target _product_name)
    add_executable(${_target}
        ${CMAKE_SOURCE_DIR}/src/minimal/code/node/cli.cpp
    )
    target_link_libraries(${_target} PRIVATE ps_cli_core)
    target_compile_definitions(${_target} PRIVATE
        PS_VERSION="${PS_VERSION}"
        PS_PRODUCT_NAME="${_product_name}"
    )
    ps_deploy_windows_runtime(${_target})
    ps_deploy_windows_qt(${_target})
endfunction()

if(PS_BUILD_MINIMAL)
    add_executable(plotscope-minimal
        # 产品入口：对位 VSCode src/vs/code/electron-main/main.ts（进程入口 = 产品身份 +
        # 命令行 + 事件循环 + 冒烟判据）；控制台路由是同层的进程级装置。
        electron-main/main.cpp
        # 应用本体（对位 vs/code/electron-main/app.ts 的 CodeApplication）：CLI 子命令分派、
        # 建 Workbench、--mcp/--shot/驱动挂载、退出码归并。入口壳只做早期分诊。
        electron-main/app.cpp
        # 渲染层启动臂（对位 vs/code/electron-browser/workbench/workbench.ts）：建服务容器 →
        # 建 Workbench → startup。工作台本体不再自己登记全局服务。
        electron-browser/workbench/workbench.cpp
        electron-main/windowsConsole.cpp)

    # 应用身份 = 配置目录名（AppConfigLocation）。开发壳与产品目标分开命名，
    # 两份配置互不覆盖（对位 VSCode 稳定版/Insiders 分目录）。
    target_compile_definitions(plotscope-minimal PRIVATE
        PS_PRODUCT_NAME="plotscope-minimal"
    )

    # 共享命令行解析与进程诊断；ps_cli_core 只链 libs 层（ps_contributions），不引入业务包。
    # A 编辑器收口：裸壳与产品同构，也链 ps_editor_scintilla —— Scintilla 是本仓唯一文本编辑器，
    # 无兜底。裸壳不链会退化成"无文本编辑器"，与 owner 裁定（只有一份编辑器）相悖。
    target_link_libraries(plotscope-minimal PRIVATE ps_minimal ps_workbench_browser ps_workbench_theme ps_base_browser ps_cli_core ps_editor_scintilla ps_workbench_contrib)
    # 对位 VSCode Code.exe：GUI 子系统，双击不挂控制台窗口；终端输出由入口首行的
    # routeStdioToConsole(false) 接回父控制台。headless 命令行归 plotscope-minimal-cli。
    set_target_properties(plotscope-minimal PROPERTIES AUTOMOC ON WIN32_EXECUTABLE TRUE)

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
    ps_add_cli_target(plotscope-minimal-cli plotscope-minimal-cli)
endif()
