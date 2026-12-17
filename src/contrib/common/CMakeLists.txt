# registry 是机制库，已在顶层 src/CMakeLists.txt 无条件编入（工作台模式也要用它），
# 此处不再重复添加，避免同一目录 add_subdirectory 两次。
#
# uischema 目录只剩呈现面 ps_uischema_widgets（渲染 + 菜单图标取色）；
# 契约与 metadata 那一半已归位 src/plotscope/dataset/common/uischema（ps_uischema）。
add_subdirectory(uischema)
