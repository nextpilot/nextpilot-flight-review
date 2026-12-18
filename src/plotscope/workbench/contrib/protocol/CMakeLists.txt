find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# 协议页：普通 Workbench Contribution，声明 customEditor 并注册 provider。
# 只链 ps_minimal 公开面 + 协议逻辑库 + Qt，不链外壳实现、不链意图层。
add_library(ps_contrib_protocol OBJECT
    ProtocolEditorContribution.cpp ProtocolEditorContribution.h
    ProtocolEditorProvider.cpp ProtocolEditorProvider.h
    ProtocolEditorWidget.cpp ProtocolEditorWidget.h
)
target_include_directories(ps_contrib_protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_contrib_protocol PUBLIC ps_minimal ps_plotscope_base ps_protocol Qt6::Widgets Qt6::Core PRIVATE ps_minimal)
set_target_properties(ps_contrib_protocol PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
