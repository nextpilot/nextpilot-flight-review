# ps_business_registry：业务对象树（不是 VSCode platform/registry 的通用 Registry）。
add_library(ps_business_registry STATIC
    src/RegistryTree.cpp
    src/RegistryNode.cpp
    include/Registry.h
    include/RegistryNode.h
    include/RegistryTree.h
    include/TypedRegistry.h
    include/StaticAutoRegistry.h
)
target_include_directories(ps_business_registry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_business_registry PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_business_registry PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
