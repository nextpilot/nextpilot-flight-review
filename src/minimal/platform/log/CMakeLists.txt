find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_log：VSCode platform/log/common 的 ILogService 子集。
add_library(ps_log STATIC
    common/fileLog.cpp
    common/fileLog.h
    common/logService.cpp
    common/logService.h
)
target_include_directories(ps_log PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ps_log PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_log PROPERTIES AUTOMOC ON)
