# 平台策略层：`PolicyValue` / `PolicyDefinition` 与 `IPolicyService` 契约（纯头，不拉 Qt Gui/Widgets）。
# 对位 VSCode vs/platform/policy/common：源与头同处 common/，无 include/ 容器。
add_library(ps_policy INTERFACE)
target_include_directories(ps_policy INTERFACE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_policy INTERFACE Qt6::Core ps_foundation)
