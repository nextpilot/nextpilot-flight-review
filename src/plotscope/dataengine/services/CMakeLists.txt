# ps_dataengine_service —— 数据引擎取数口的进程级实现。
#
# OBJECT 而不是 STATIC：本库含自注册 TU（静态对象在加载期把 descriptor 塞进 DI 容器），
# 静态库会丢弃未被引用的目标文件，注册会静默失效。消费者直接链接本库，目标文件随之
# 进入最终产物。
#
# 只在全量模式接线（src/CMakeLists.txt 装配段），因为它依赖摄取层与录制模块。
add_library(ps_dataengine_service OBJECT
    DataEngineService.cpp
    DataEngineService.h
    DataModelService.cpp
    DataModelService.h
    ModelService.cpp
    ModelService.h
)
target_include_directories(ps_dataengine_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_dataengine_service
    PUBLIC ps_dataengine_services ps_dataset ps_context ps_recording ps_dataformat Qt6::Core)
set_target_properties(ps_dataengine_service PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
