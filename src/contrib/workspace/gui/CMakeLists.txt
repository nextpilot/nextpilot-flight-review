find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)

# workspace 功能的**呈现层**：打开/保存工作区预设的 GUI 交互（选名/列预设）。
#
# 为什么与 headless 器官（ps_contrib_workspace）分成两个产物：
#   器官是纯逻辑（预设落盘与重建，CLI 也要链接），headless 纯净；
#   呈现层含 QWidget，只能被 GUI 链接。
#
# 层契约：不链接 ps_contrib_workspace（同层横向禁止）——落盘与重建经
# workspace.preset.* 意图回模块，呈现层只依赖机制头。
#
# OBJECT 库：保证自注册 TU（PS_REGISTER_DIALOG_LAUNCHER）一定参与链接。
add_library(ps_contrib_workspace_gui OBJECT
    WorkspaceCommands.cpp
)
target_link_libraries(ps_contrib_workspace_gui PUBLIC ps_context ps_actions ps_contributions ps_views ps_instantiation Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_contrib_workspace_gui PROPERTIES AUTOMOC ON CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)
