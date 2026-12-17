# dataset/common：数据侧公共契约与地基（uischema 参数表 / 解析器契约 / transform 适配 / 数据集模型）。
# transform 不单独成 target：Transform.cpp 产 uischema::ParamSpec，与 uischema 同层同 namespace，
# 由 ps_uischema 直接编入（拆开会形成 transform ↔ uischema 循环依赖）。
add_subdirectory(uischema)
add_subdirectory(parser)
# 数据地基：Dataset 门面 + DatasetTable 保活容器 + Rust kernel（ps-abi 经 ps_kernel 进入）。
add_subdirectory(model)
# 自定义协议解码内核（字节→顺序段，纯逻辑）：数据侧知识，故属 dataset。
# 协议目录/编辑器仍是工作台贡献，住 workbench/contrib/protocol。
add_subdirectory(protocol)
# 数据格式身份表（含解析器身份索引；注册机制在骨架 platform/extensions，声明来源是 toolbox/插件）。
add_subdirectory(datatypes)
