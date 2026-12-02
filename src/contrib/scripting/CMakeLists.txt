find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

if(NOT TARGET lua::lua)
    message(FATAL_ERROR "缺少 lua::lua 目标：主工程 CMakeLists.txt 需要先引入 3rdparty/lua")
endif()

# 普通 Workbench Contribution：只保留 Lua 编辑器与 LuaEngine。
# 旧 batch/python/filter/marker/transform 业务文件不参与本 target。
add_library(ps_contrib_scripting OBJECT
    ScriptingContribution.cpp
    ScriptingContribution.h
    LuaEditorProvider.cpp
    LuaEditorProvider.h
    LuaEditorWidget.cpp
    LuaEditorWidget.h
    LuaEngine.cpp
    LuaEngine.h
)
target_include_directories(ps_contrib_scripting PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src/contrib/common/intent/include
)
target_link_libraries(ps_contrib_scripting PUBLIC ps_minimal lua::lua Qt6::Widgets Qt6::Core)
set_target_properties(ps_contrib_scripting PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
