find_package(Qt6 REQUIRED COMPONENTS Core)

# OBJECT 库而非 STATIC：自注册依赖 TU 里的静态对象构造函数，
# 静态库中未被引用的目标文件会被链接器丢弃，导致注册不生效。
# OBJECT 库的所有目标文件必然参与链接，注册一定发生。
# 格式声明层（FormatParser：id/suffixes/schema/probe）与活跃 SPI parser（字节→批）并留：
# 二者互补——声明层回答"如何配置/探测"，SPI 层执行解析。旧 CommonPack（workbench::Pack +
# PS_REGISTER_PACK，已被 registerBuiltinExtension 取代）是死代码，已删除。
add_library(ps_builtin_formats OBJECT
    CsvFormatParser.cpp
    CsvFormatParser.h
    CsvImportProbe.cpp
    CsvImportProbe.h
    CustomProtocolFormatParser.cpp
    CustomProtocolFormatParser.h
    CsvParser.cpp
    CsvParser.h
    CustomProtocolParser.cpp
    CustomProtocolParser.h
    PspxParser.cpp
    PspxParser.h
)
target_include_directories(ps_builtin_formats PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# CsvFormatParser/CustomProtocolFormatParser 继承 IMessageParser（属 ps_parser），
# 链 ps_parser 才能拿到该头与 ParamSpec.h；ps_protocol 只提供解码内核、不传这条链。
# 链 ps_parser 才带进 IMessageParser 与 ParamSpec 头；ps_protocol 只给解码内核。
target_link_libraries(ps_builtin_formats PUBLIC ps_context ps_protocol ps_parser)
set_target_properties(ps_builtin_formats PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
