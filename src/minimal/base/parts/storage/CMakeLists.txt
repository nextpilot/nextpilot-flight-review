# ps_storage_base：对位 VSCode `base/parts/storage` —— 存储骨架，不属于任何服务。
#   common/storage.{h,cpp} ← base/parts/storage/common/storage.ts
#       IStorageDatabase / IStorage / Storage / MigratingStorage / IStorageOptions / StorageHint
#   node/storage.{h,cpp}   ← base/parts/storage/node/storage.ts
#       SQLiteStorageDatabase（ItemTable schema 与基准逐字一致）
# 只依赖 Qt Core / Qt Sql 与 ps_foundation，不依赖 platform / workbench；
# 上层 platform/storage 的 AbstractStorageService 通过它落盘。
find_package(Qt6 REQUIRED COMPONENTS Core Sql)

add_library(ps_storage_base STATIC
    common/storage.h
    common/storage.cpp
    node/storage.h
    node/storage.cpp
)
target_include_directories(ps_storage_base PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_storage_base PUBLIC Qt6::Core Qt6::Sql ps_foundation)
set_target_properties(ps_storage_base PROPERTIES AUTOMOC ON)