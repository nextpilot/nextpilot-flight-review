# ps_workspace_service（VSCode platform/workspace 对位）：工作区只读上下文。
add_library(ps_workspace_service STATIC
    src/WorkspaceService.cpp
    include/workspace/IWorkspaceContextService.h
    include/workspace/WorkspaceService.h
)
target_include_directories(ps_workspace_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_workspace_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_workspace_service PROPERTIES AUTOMOC ON CXX_STANDARD 17)
