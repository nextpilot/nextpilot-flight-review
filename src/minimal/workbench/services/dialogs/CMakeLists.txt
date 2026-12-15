# ps_dialog_service：对话框实现（对位基准 workbench/services/dialogs/common/dialogService.ts）。
# 含 DialogsModel（对位 workbench/common/dialogs.ts）——DialogService 持队的模型，同属 dialog 实现面。
add_library(ps_dialog_service STATIC
    common/dialogService.cpp
    common/dialogService.h
    browser/fileDialogService.cpp
    browser/fileDialogService.h
    ../../common/dialogs.cpp
    ../../common/dialogs.h
)
target_include_directories(ps_dialog_service PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_dialog_service PUBLIC Qt6::Core ps_dialogs)
set_target_properties(ps_dialog_service PROPERTIES AUTOMOC OFF)
