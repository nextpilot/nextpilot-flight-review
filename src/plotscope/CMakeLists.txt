# plotscope 树：产品侧底座与数据平面（业务方言层），与 minimal（对位 VSCode 骨架）平级。
# 层序：base ← dataset。base 只放与 VSCode 对位无关的产品公共类型（Result / 错误码表），
# dataset 放数据侧契约与地基（uischema / transform / 解析器 / 数据集模型，后者对位 editor：
# 自成一层引擎，不是某个业务包的内部实现）。
#
# 整棵树只随全量模式编（由 src/CMakeLists.txt 的守卫决定）：minimal（qcodelite）要能独立
# 复用，骨架闭包不引 plotscope 任何一件。
add_subdirectory(base)
add_subdirectory(dataset)
