# 汽车领域包：领域实现已下沉到子目录（mdf / blf）的 SPI parser。
# 旧 AutomotivePack（依赖已删的 ExtensionRegistry/Pack）是死代码，已删除。
# 保留 INTERFACE 占位，使 bench / dataset_tables 既有链接面无需改动；真正的解析器
# 由 ps_parser_mdf / ps_parser_blf 提供。呈现层（automotive/gui）已删（老架构死代码）。
add_library(ps_toolbox_automotive INTERFACE)
