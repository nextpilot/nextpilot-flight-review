find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# ps_uischema：业务参数表单/属性面板 metadata 与渲染（不是 VSCode theme）。
add_library(ps_uischema STATIC
    src/SchemaEngine.cpp
    src/FormSchema.cpp
    src/Selection.cpp
    src/PropertySchema.cpp
    # TransformParam→ParamSpec 适配（transformParamSpecs）产 uischema::ParamSpec，
    # 与 uischema 同 namespace、同层；全量测试 test_transform_adapter 需要它参与构建。
    ../transform/Transform.cpp
    ../transform/Transform.h
    include/ParamSpec.h
    include/FormSchema.h
    include/SchemaEngine.h
    include/Selection.h
    include/PropertySchema.h
)
# 源码 include 用 "contrib/common/result.h"/"base/common/errors.h" 这类从 src/ 起算的路径，
# 与 ps_dataset 等机制库一致，需把 src/ 根加进 include 路径——源码按 "contrib/common/…"
# 这类从 src/ 起算的路径写 include。
target_include_directories(ps_uischema PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../transform
    ${CMAKE_SOURCE_DIR}/src)
# 只链真正用到的 foundation：SchemaEngine/FormSchema/Selection/PropertySchema 均不引用
# actions/contributions/views。PUBLIC 只挂 foundation：挂那三个 L3 库会触发层契约倒挂
# （L1 → L3），属过度链接。菜单图标在 uischema_widgets（MenuIcons.cpp）里，
# 若将来需要 MenuId 由调用方注入，不反向依赖 platform 实现。
target_link_libraries(ps_uischema PUBLIC Qt6::Core Qt6::Gui ps_foundation)
set_target_properties(ps_uischema PROPERTIES AUTOMOC ON)

add_library(ps_uischema_widgets STATIC
    src/QtFieldRenderer.cpp
    include/QtFieldRenderer.h
    src/MenuIcons.cpp
    include/MenuIcons.h
)
target_include_directories(ps_uischema_widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# MenuIcons.cpp 用 WorkbenchThemeService::themeColor 取主题色（符号在 ps_workbench_theme）；
# 这也决定了 ps_uischema_widgets 的层号是 L3（见 architecture_contract.py），非 L1。
target_link_libraries(ps_uischema_widgets PUBLIC ps_uischema ps_workbench_theme Qt6::Widgets)
set_target_properties(ps_uischema_widgets PROPERTIES AUTOMOC ON)
