# ps_contributions —— contributes 解析 + Workbench../../../editor/browser/services/contributionsRegistry
# 本目录对位 VSCode workbench/common/contributions.ts 模块；C++ 一类一对 .h/.cpp，
# 故落在同名目录，属合理拆分，不代表 VSCode 存在同名子目录。
add_library(ps_contributions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../contributions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../contributions.h
    # CLI 命令贡献点（本产品本地扩展，对位 commandsRegistry 的进程级注册）：
    # 放这里而非 code/node，是为让 src/contrib 能合法 include workbench/common/cliCommands.h。
    ${CMAKE_CURRENT_SOURCE_DIR}/../cliCommands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../cliCommands.h
    # contributes 声明层归位（对位基准 extensions.ts 的 IExtensionContributions 家族）：
    # 从 contributions.cpp 合并体拆出，独立编译，保持 parseManifestContributes 符号在 ps_contributions。
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/extensions/common/extensionContributions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/extensions/common/extensionContributions.h
)
target_include_directories(ps_contributions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# isKnownMenuPlace（menus extension point 的 place 白名单）由 ps_actions 提供；
# 显式直链，避免依赖上层 target 的传递链接顺序。
target_link_libraries(ps_contributions PUBLIC ps_foundation ps_instantiation ps_actions Qt6::Core)
target_compile_features(ps_contributions PUBLIC cxx_std_17)
