# Scintilla 5.6.9（HPND）—— Qt 端口 ScintillaEditBase + 核心，逐字节 vendored。
# 不编上游 Qt 端口自带的 .pro；按同一份 SOURCES 清单用 CMake 编静态库。
# QTextCodec 兼容：compat/ 提供最小同名实现，避免引入可选模块 Qt6Core5Compat；
# compat 目录在 include 路径最前，上游源码不改一字。

file(GLOB SCINTILLA_CORE CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx")
set(SCINTILLA_QT_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/qt/ScintillaEditBase/PlatQt.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/qt/ScintillaEditBase/ScintillaQt.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/qt/ScintillaEditBase/ScintillaEditBase.cpp")

add_library(scintilla STATIC ${SCINTILLA_CORE} ${SCINTILLA_QT_SOURCES})
add_library(scintilla::scintilla ALIAS scintilla)

# 头路径只对 Scintilla 自身编译生效：不向使用方 PUBLIC 泄漏 include 目录，
# 编辑器承载层在 ps_editor_scintilla 内以 PRIVATE 显式取用；其他目标想 include 也拿不到。
target_include_directories(scintilla PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/qt/ScintillaEditBase")
# compat 只对内部编译生效，不泄漏给使用方（使用方不需要 QTextCodec）。
target_include_directories(scintilla PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/compat")

# NDEBUG 交给构建类型决定（Release 自带，Debug 保留 Scintilla 内部断言便于排查）。
target_compile_definitions(scintilla PRIVATE SCINTILLA_QT=1 MAKING_LIBRARY=1)
target_compile_features(scintilla PUBLIC cxx_std_17)
target_link_libraries(scintilla PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets)

set_target_properties(scintilla PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(scintilla PRIVATE /W3 /bigobj)
endif()
