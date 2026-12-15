# ps_storage（VSCode platform/storage 对位）：运行态/窗口状态的键值落点。
# 与 configuration 分开：settings.json 只放用户可编辑配置，UI 运行态走这里。
# 对位基准 AbstractStorageService + IStorage 后端骨架：通用逻辑下沉到抽象基类，
# 具体 StorageService 只实现钩子；存储骨架（IStorage/Storage/SQLiteStorageDatabase）已归位 base/parts/storage，
# AbstractStorageService 与本目标同层；两者都用 Qt signal
# 承载基准事件，故本目标开启 AUTOMOC。落盘为基准的 state.vscdb + ItemTable（Qt6::Sql）。
add_library(ps_storage STATIC
    common/storage.h
    common/abstractStorageService.h
    common/abstractStorageService.cpp
    ../userDataProfile/common/userDataProfile.h
    ../workspace/common/workspace.h
    common/storageService.h
    common/storageService.cpp
)
target_include_directories(ps_storage PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_storage PUBLIC Qt6::Core Qt6::Sql ps_storage_base ps_foundation ps_instantiation)
set_target_properties(ps_storage PROPERTIES AUTOMOC ON)
