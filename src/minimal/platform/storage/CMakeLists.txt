# ps_storage_service（VSCode platform/storage 对位）：运行态/窗口状态的键值落点。
# 与 configuration 分开：settings.json 只放用户可编辑配置，UI 运行态走这里。
add_library(ps_storage_service STATIC
    src/StorageService.cpp
    include/storage/IStorageService.h
    include/storage/StorageService.h
)
target_include_directories(ps_storage_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_storage_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_storage_service PROPERTIES AUTOMOC OFF)
