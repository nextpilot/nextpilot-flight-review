# ps_working_copy_service：工作副本登记/脏态跟踪/备份恢复（对位基准 workbench/services/workingCopy）。
# 本库是 service 实现面（契约层）——独立成库而非并进 ps_workbench_browser，使
# ps_editor_scintilla 能合法调用 registerWorkingCopy/notifyChanged/notifySaved，
# 不构成倒挂。
# 对位基准：workingCopyService.ts / workingCopyBackupService.ts / workingCopyBackupTracker.ts。
add_library(ps_working_copy_service STATIC
    common/workingCopy.h
    common/workingCopyService.cpp
    common/workingCopyService.h
    common/workingCopyBackup.h
    common/workingCopyBackupService.cpp
    common/workingCopyBackupService.h
    common/workingCopyBackupTracker.cpp
    common/workingCopyBackupTracker.h
)
target_include_directories(ps_working_copy_service PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_working_copy_service PUBLIC Qt6::Core Qt6::Gui ps_instantiation ps_foundation)
set_target_properties(ps_working_copy_service PROPERTIES AUTOMOC ON)
