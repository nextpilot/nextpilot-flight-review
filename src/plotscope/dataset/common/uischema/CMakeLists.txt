find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_uischema：数据侧参数 metadata 契约（ParamSpec / PropertySchema / FormSchema /
# SchemaEngine / Selection），以及 TransformParam→ParamSpec 适配（transformParamSpecs）。
# 不含任何渲染：QtFieldRenderer / MenuIcons 属工作台呈现面，留在业务区 ps_uischema_widgets。
add_library(ps_uischema STATIC
    src/SchemaEngine.cpp
    src/FormSchema.cpp
    src/Selection.cpp
    src/PropertySchema.cpp
    # Transform 适配与 uischema 同层同 namespace（产 uischema::ParamSpec），故同 target 编入；
    # 拆成独立库会形成 transform ↔ uischema 循环依赖。全量测试 test_transform_adapter 消费它。
    ../transform/Transform.cpp
    ../transform/Transform.h
    include/ParamSpec.h
    include/FormSchema.h
    include/SchemaEngine.h
    include/Selection.h
    include/PropertySchema.h
)
# 源码 include 按从 src/ 起算的路径写（"base/common/errors.h"、"plotscope/base/common/result.h"），
# 故 include 根带 src/；层内头按短名互引（"ParamSpec.h"）。
target_include_directories(ps_uischema PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../transform)
# 只链真正用到的：SchemaEngine/FormSchema/Selection/PropertySchema 不引 actions/contributions/views，
# 挂那三个契约层库会触发「机制库 → 契约层」倒挂。plotscope 底座（Result）以 INTERFACE 声明。
target_link_libraries(ps_uischema PUBLIC Qt6::Core Qt6::Gui ps_foundation ps_plotscope_base)
set_target_properties(ps_uischema PROPERTIES AUTOMOC ON)
