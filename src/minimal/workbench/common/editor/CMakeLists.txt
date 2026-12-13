# ps_editor_group_model：VSCode `workbench/common/editor/editorGroupModel.ts`（1.148.0）的 C++ 对位。
# 纯数据模型（editors/mru/preview/sticky/selection/transient/locked 状态机 + 变更事件），
# 只依赖 Qt Core 与 base::Disposable，headless 可用、可独立单测；不依赖 QWidget/ADS。
add_library(ps_editor_group_model STATIC
    editorGroupModel.cpp
    editorGroupModel.h
    editorInput.h
    tabDoubleClickModel.h
)
target_include_directories(ps_editor_group_model PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_editor_group_model PUBLIC ps_foundation Qt6::Core)
target_compile_features(ps_editor_group_model PUBLIC cxx_std_17)
