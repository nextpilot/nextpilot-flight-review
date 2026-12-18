# ps_recording：录制（sink）独立模块。
# 数据流出口：把已解析数据/原始字节送到 file / UDP 等目的地。
# 格式(raw/mcap) × 后端(file/udp) 正交组合，多路互不干扰。
find_package(Qt6 REQUIRED COMPONENTS Core Gui Network)
#
# STATIC 库：能力选项表（RecordingFormat/Backend）由 Recorders
# 构造函数显式 installBuiltin*，不依赖静态对象自注册。STATIC 让 PUBLIC 链接
# 依赖正确传播到最终可执行文件（OBJECT 库的对象文件不会跨 OBJECT 边界传播）。
add_library(ps_recording STATIC
    Sink.cpp Sink.h
    Recorder.cpp Recorder.h
    RawCodec.cpp RawCodec.h
    McapCodec.cpp McapCodec.h
    RecordingFormat.cpp RecordingFormat.h
    RecordingBackend.cpp RecordingBackend.h
    Recorders.cpp Recorders.h
)
# PUBLIC include 根设为 dataengine/，让消费者以 recording/Xxx.h 引用本模块公共头；
# plotscope 树根由 ps_plotscope_base 导出，跨层头写 base/common/result.h 即可。
target_include_directories(ps_recording PUBLIC ${CMAKE_SOURCE_DIR}/src/plotscope/dataengine)
# Sink 用 QUdpSocket/QHostAddress（Network），Codec 用 QFile（Core），AUTOMOC 需要 Gui。
# ps_plotscope_base 带出 plotscope 树根（base/common/result.h 的 include 根）。
target_link_libraries(ps_recording PUBLIC ps_plotscope_base ps_foundation Qt6::Core Qt6::Gui Qt6::Network)
set_target_properties(ps_recording PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
