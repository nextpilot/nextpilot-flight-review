# 机器人领域包：领域实现已下沉到子目录（rosbag2）的 SPI parser。
# 旧 RoboticsPack（依赖已删的 ExtensionRegistry/Pack）是死代码，已删除。
# 保留 INTERFACE 占位，使 bench / dataset_tables 既有链接面无需改动；真正的解析器
# 由 ps_parser_rosbag2 提供。
add_library(ps_toolbox_robotics INTERFACE)
