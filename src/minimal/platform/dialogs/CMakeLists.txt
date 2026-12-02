# ps_dialogs（VSCode platform/dialogs 对位）：headless 对话框接缝。
add_library(ps_dialogs STATIC
    src/DialogService.cpp
    include/dialogs/IDialogService.h
    include/dialogs/DialogService.h
)
target_include_directories(ps_dialogs PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_dialogs PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_dialogs PROPERTIES AUTOMOC OFF)
