# ps_parser_core：解析器契约与 provider 注册底座（工作台模式也编，供数据摄取用）。
# 只含不依赖 uischema 的部分：ParserProviders / IByteSource / Domain + ps_*_spi.h。
# 依赖 foundation(Result)，headless 可用，不碰契约层。
add_library(ps_parser_core STATIC
    src/IByteSource.cpp
    src/ParserProviders.cpp
    src/Domain.cpp
    include/IByteSource.h
    include/ParserProviders.h
    include/Domain.h
    include/ps_parser_spi.h
    include/ps_message_parser_spi.h
)
target_include_directories(ps_parser_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_parser_core PUBLIC Qt6::Core ps_foundation)

# ps_parser：完整消息解析契约（含 IMessageParser → ParamSpec/uischema）。
# IMessageParser 依赖 ps_uischema（机制库，但经 MenuIcons 连带 theme 服务）。
# 工作台模式没有任何 target 消费完整版（协议页贡献链的是 ps_protocol），
# 数据摄取走 ps_parser_core，故工作台模式不定义 ps_parser，避免吞 uischema 依赖链。
if(NOT PS_WORKBENCH_ONLY)
  add_library(ps_parser STATIC
      src/IMessageParser.cpp
      include/DecodedFrame.h
      include/IMessageParser.h
  )
  target_include_directories(ps_parser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(ps_parser PUBLIC ps_parser_core ps_uischema)
endif()
