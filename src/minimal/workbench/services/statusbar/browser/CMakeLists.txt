find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_statusbar：VSCode workbench/services/statusbar/browser 的 IStatusbarService 实现。
add_library(ps_statusbar STATIC
    StatusbarService.cpp
    StatusbarService.h
)
target_include_directories(ps_statusbar PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_statusbar PUBLIC Qt6::Core ps_workbench ps_actions ps_contributions ps_views ps_foundation)
set_target_properties(ps_statusbar PROPERTIES AUTOMOC ON CXX_STANDARD 17)
