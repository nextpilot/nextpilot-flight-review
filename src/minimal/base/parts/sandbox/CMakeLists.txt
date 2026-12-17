# ps_sandbox_base：对位 VSCode `base/parts/sandbox` —— 沙箱渲染进程公共契约，不属于任何服务。
#   common/sandboxTypes.h ← base/parts/sandbox/common/sandboxTypes.ts（ISandboxConfiguration）
# 纯声明头；依赖 base/common 的 product / platform 契约，不依赖 platform / workbench。
add_library(ps_sandbox_base INTERFACE)
target_include_directories(ps_sandbox_base INTERFACE ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_sandbox_base INTERFACE Qt6::Core ps_foundation)
