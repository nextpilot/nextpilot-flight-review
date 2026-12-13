find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_clipboard：VSCode platform/clipboard 契约对位。
# clipboardService.h = IClipboardService（clipboardService.ts，只落 readText/writeText 两条），
# browser/clipboardService.{h,cpp} = Qt 承载实现（QClipboard）。命令层经服务标识取用，
# 不直接摸 QApplication::clipboard，保证 editor contrib 与平台隔离。
add_library(ps_clipboard STATIC
    common/clipboardService.h
    browser/clipboardService.cpp
    browser/clipboardService.h
)
target_include_directories(ps_clipboard PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(ps_clipboard PUBLIC Qt6::Core Qt6::Gui ps_instantiation)
set_target_properties(ps_clipboard PROPERTIES AUTOMOC OFF)
