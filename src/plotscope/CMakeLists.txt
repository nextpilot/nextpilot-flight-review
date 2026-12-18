# plotscope 树：产品树（业务方言层），与 minimal（对位 VSCode 骨架）平级。
# 目录：base/（产品底座）← dataengine/（数据引擎）← workbench/ 与 toolbox/（工作台贡献与内置扩展）。
# 本文件只接自包含的底座与数据平面；业务包（contrib/toolbox）由 src/CMakeLists.txt 的
# 装配段按顺序接线——它们与 minimal 的 target 交替依赖，整段搬进来会打乱顺序。
# 层序：base ← dataengine。base 只放与 VSCode 对位无关的产品公共类型（Result / 错误码表），
# dataengine 放数据侧契约与地基（uischema / transform / 解析器 / 数据集模型，后者对位 editor：
# 自成一层引擎，不是某个业务包的内部实现）。
#
# 整棵树只随全量模式编（由 src/CMakeLists.txt 的守卫决定）：minimal（qworkbench）要能独立
# 复用，骨架闭包不引 plotscope 任何一件。
add_subdirectory(base)
add_subdirectory(dataengine)
