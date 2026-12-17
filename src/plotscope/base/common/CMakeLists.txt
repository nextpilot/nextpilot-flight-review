# ps_plotscope_base：plotscope 树最底层的产品公共类型（当前只有 result.h）。
# 纯头、无源文件，故按 INTERFACE 承载：消费方链上它就等于声明「我吃 plotscope 底座」，
# include 根仍是 src/（跨层写 "plotscope/base/common/result.h"），与 ps_foundation 同口径。
add_library(ps_plotscope_base INTERFACE)
target_include_directories(ps_plotscope_base INTERFACE ${CMAKE_SOURCE_DIR}/src)
