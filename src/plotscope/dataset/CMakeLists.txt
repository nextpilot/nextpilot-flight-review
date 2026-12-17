# dataset 层：数据平面引擎（对位 VSCode editor/common/model 的位置，不含 UI）。
add_subdirectory(common)
# 数据侧自带贡献：内置格式的解析/探测实现（对位 editor/contrib）。
# 与 common 分开：common 是机制，contrib 是可增的格式实现。
add_subdirectory(contrib)
