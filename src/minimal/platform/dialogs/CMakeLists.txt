# ps_dialogs_service（VSCode platform/dialogs 对位）：headless 对话框接缝。
add_library(ps_dialogs_service STATIC
    src/HeadlessDialogService.cpp
    include/dialogs/IDialogService.h
    include/dialogs/HeadlessDialogService.h
)
target_include_directories(ps_dialogs_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_dialogs_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_dialogs_service PROPERTIES AUTOMOC OFF CXX_STANDARD 17)
