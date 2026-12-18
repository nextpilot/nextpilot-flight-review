# Lexilla 5.6.0（HPND）—— 只 vendored 本产品需要的 lexer + lexlib。
# 上游 src/Lexilla.cxx 静态引用全部 125 个 lexer，裁到本产品语言集会链接失败，
# 因此不编它：改由 editor 层的小工厂直接对每个 LexerModule 调 Create()。
# lexlib / lexers 源码逐字节保持不变。

file(GLOB LEXILLA_LEXLIB CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lexlib/*.cxx")
set(LEXILLA_LEXERS
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexLua.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexPython.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexCPP.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexJSON.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexYAML.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexMarkdown.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexBash.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexCmake.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexCSS.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexHTML.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexSQL.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexConf.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexMake.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexDiff.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexBatch.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexRust.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexers/LexRuby.cxx")

add_library(lexilla STATIC ${LEXILLA_LEXLIB} ${LEXILLA_LEXERS})
add_library(lexilla::lexilla ALIAS lexilla)

# 头路径只对 Lexilla 自身编译生效：不向使用方 PUBLIC 泄漏 include 目录
# （含 Scintilla 核心头），承载层在 ps_editor_scintilla 内以 PRIVATE 显式取用。
target_include_directories(lexilla PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/lexlib"
    # ILexer.h / Scintilla.h 来自 Scintilla 核心
    "${CMAKE_CURRENT_SOURCE_DIR}/../scintilla/include")

# 上游 Lexilla 5.6.0 按 --std=c++20 编译：部分 lexer（LexCPP/LexBash/...）用了
# std::ranges / std::string_view::starts_with / map::contains / std::erase_if 等 C++20
# 语法。只给本静态库的编译提级到 cxx_std_20（PRIVATE，不传播到本仓 C++17 主工程）：
# Lexilla 对外接口是 ILexer5* + C 风格指针，边界无 STL 容器，PRIVATE 提升不破坏 ABI。
target_compile_features(lexilla PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(lexilla PRIVATE /W3 /bigobj)
endif()
