# 工作台模式下 code/ 只保留最小入口（minimal/）。
# 完整产品的组合根（ps_app / CLI / GUI）属于业务装配，由 src/CMakeLists.txt 在
# PS_WORKBENCH_ONLY=OFF 时才 add_subdirectory(code)。
