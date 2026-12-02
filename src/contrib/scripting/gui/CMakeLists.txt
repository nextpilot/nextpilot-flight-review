find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)

# script 功能的**呈现层**：工作台停靠面板（files/editor/console/debug）。
# 另含两个 VSCode 内置视图的实现（workbench.panel.repl / workbench.panel.markers）：
# 对位内置 contrib（debug / markers），声明与 provider 都在本模块侧，工作台不代声明。
#
# 为什么与 headless 器官（ps_contrib_scripting）分成两个产物：
#   器官是纯逻辑（Lua/Python 执行、过滤、标记），headless 纯净，CLI 也要链接；
#   呈现层含 QWidget，只能被 GUI 链接。
#
# 层契约：不链接 ps_contrib_scripting（同层横向禁止）——执行/REPL 经 viewAction
# script.workbench.* 回模块，面板只依赖 ps_context 的机制头。
#
# OBJECT 库：保证装配 TU 一定参与链接（静态库中未被引用的目标文件会被
# 链接器丢弃）。A2c：面板自注册已退场，装配统一在 ScriptViewFactories。
add_library(ps_contrib_scripting_gui OBJECT
    ScriptViewFactories.cpp
    ScriptViewFactories.h
    ScriptPanels.cpp
    ScriptPanels.h
    BatchPanel.cpp
    BatchPanel.h
    ScriptCommands.cpp
    DebugConsolePanel.cpp
    DebugConsolePanel.h
    ProblemsPanel.cpp
    ProblemsPanel.h
)
target_include_directories(ps_contrib_scripting_gui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# ps_workbench_theme：gutter 断点圆点按语义 token 取色（验收 8），主题库归 L3 共享层。
# 依赖方向仍是 呈现层 -> 共享 UI 基础设施，不依赖 ps_workbench_browser。
target_link_libraries(ps_contrib_scripting_gui PUBLIC ps_context ps_actions ps_contributions ps_views ps_instantiation ps_workbench_theme Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_contrib_scripting_gui PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
