# ps_dataset：数据地基（Dataset 门面 + DatasetTable 保活容器）
#
# 只依赖 Rust kernel（ps_kernel，源码就在本目录 kernel/）+ Qt Core + ps_foundation（errors.h）
# + plotscope 底座（Result），本库是 Rust 内核在 C++ 侧的门面：C ABI（ps-abi）+
# Dataset/DatasetTable 的 C++ 包装。不碰业务区任何类型（parser / intent / 飞行 / CAN）。
# 任何想用数据模型的消费者可只链本库，不必吞下整个 ps_context。
add_library(ps_dataset STATIC
    src/Dataset.cpp
    src/ContentFingerprint.cpp
    include/Dataset.h
    include/DatasetTable.h
    include/Source.h
    include/DataSource.h
    include/ChannelMime.h
    include/ContentFingerprint.h
)

# src/ 根由 ps_plotscope_base 导出：DatasetTable.h 写 "plotscope/base/common/result.h"、
# "plotscope/base/common/ErrorCodes.h" 这类从 src/ 起算的完整路径。
target_include_directories(ps_dataset PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# ps_kernel: Rust ps-abi（Dataset 的 C ABI 门 + dataset catalog find）；ps_foundation: errors.h。
# 业务表用自有 Qt 容器，source 运行时数据内联在编排器，不再依赖通用 registry 库。
# Qt6::Gui：ChannelMime.h 的 QMimeData 属 QtGui 值类型，不是 Widgets，headless 亦可链。
target_link_libraries(ps_dataset PUBLIC ps_kernel ps_foundation ps_plotscope_base Qt6::Core Qt6::Gui)
set_target_properties(ps_dataset PROPERTIES AUTOMOC ON)
