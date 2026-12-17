# dataset/common：数据侧公共契约与地基（uischema 参数表 / 解析器契约 / transform 适配 / 数据集模型）。
# transform 不单独成 target：Transform.cpp 产 uischema::ParamSpec，与 uischema 同层同 namespace，
# 由 ps_uischema 直接编入（拆开会形成 transform ↔ uischema 循环依赖）。
add_subdirectory(uischema)
add_subdirectory(parser)
# 数据地基：Dataset 门面 + DatasetTable 保活容器 + Rust kernel（ps-abi 经 ps_kernel 进入）。
add_subdirectory(model)
