# ps_dataengine_services —— 数据引擎对工作台暴露的取数契约（接口库，只带头）。
#
# 取数口：打开的文档表、摄取编排、派生序列这些会话期运行时数据的唯一访问面。
# 只导出 include 与地基依赖，不带实现；实现住 dataengine/services。
add_library(ps_dataengine_services INTERFACE)
target_include_directories(ps_dataengine_services INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    # 契约头的成员类型来自数据地基与摄取层，消费者不必再单独找这两个目录。
    ${CMAKE_SOURCE_DIR}/src/plotscope/dataengine/ingest)
target_link_libraries(ps_dataengine_services INTERFACE ps_dataset)
