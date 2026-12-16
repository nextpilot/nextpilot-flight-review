# registry 是机制库，已在顶层 src/CMakeLists.txt 无条件编入（工作台模式也要用它），
# 此处不再重复添加，避免同一目录 add_subdirectory 两次。
add_subdirectory(uischema)
