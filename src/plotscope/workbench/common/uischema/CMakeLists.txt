find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# ps_uischema_widgets：uischema 的呈现面（参数表单渲染 + 菜单图标取色）。
# 契约与 metadata（ParamSpec / PropertySchema / FormSchema / SchemaEngine / Selection）
# 已按分层归位 src/plotscope/dataengine/common/uischema（ps_uischema），本目录只留 UI 这一半：
# MenuIcons.cpp 用 WorkbenchThemeService::themeColor（符号在 ps_workbench_theme），
# 这条依赖决定了它留在业务区，不能住进 plotscope 底座树。
add_library(ps_uischema_widgets STATIC
    src/QtFieldRenderer.cpp
    include/QtFieldRenderer.h
    src/MenuIcons.cpp
    include/MenuIcons.h
)
target_include_directories(ps_uischema_widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_uischema_widgets PUBLIC ps_uischema ps_workbench_theme Qt6::Widgets)
set_target_properties(ps_uischema_widgets PROPERTIES AUTOMOC ON)
