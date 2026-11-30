find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# ps_uischema：业务参数表单/属性面板 metadata 与渲染（不是 VSCode theme）。
add_library(ps_uischema STATIC
    src/SchemaEngine.cpp
    src/FormSchema.cpp
    src/Selection.cpp
    src/PropertySchema.cpp
    include/ParamSpec.h
    include/FormSchema.h
    include/SchemaEngine.h
    include/Selection.h
    include/PropertySchema.h
)
target_include_directories(ps_uischema PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_uischema PUBLIC Qt6::Core Qt6::Gui ps_foundation ps_actions ps_contributions ps_views ps_intent)
set_target_properties(ps_uischema PROPERTIES CXX_STANDARD 17 AUTOMOC ON)

add_library(ps_uischema_widgets STATIC
    src/QtFieldRenderer.cpp
    include/QtFieldRenderer.h
    src/MenuIcons.cpp
    include/MenuIcons.h
)
target_include_directories(ps_uischema_widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_uischema_widgets PUBLIC ps_uischema Qt6::Widgets)
set_target_properties(ps_uischema_widgets PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
