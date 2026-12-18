# ps_plotscope_base：plotscope 树最底层的产品公共类型（当前只有 result.h）。
# 纯头、无源文件，故按 INTERFACE 承载：消费方链上它就等于声明「我吃 plotscope 底座」，
# include 根是 src/plotscope（层内写 "base/common/result.h"），与 minimal 各库导出
# src/minimal 同口径——两棵树各自以树根为 include 根，互引时不带树名前缀。
add_library(ps_plotscope_base INTERFACE)
target_include_directories(ps_plotscope_base INTERFACE ${CMAKE_SOURCE_DIR}/src/plotscope)
