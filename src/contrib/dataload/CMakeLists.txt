find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network)

# 数据工作台贡献：按 VSCode 贡献分类归位（目录 = CMake 边界）。
#   service/   领域中枢（DI 契约与实现）
#   commands/  命令层（DatasetCommands handler 全集 + DataImportContribution 导入命令）
#   views/     视图层（数据源树、对话框、视图装配）
#   editors/   customEditor / textModel（数据表格、dataset 虚拟文档）
#   workbench/ 工作台 chrome（Ribbon 页 + 状态栏）
#   io/        导出落地（XlsxWriter）
# 按 VSCode 工作台贡献 1:1 接入：构造注入 ServicesAccessor，运行层注册拿 IDisposable，
# dispose 精确撤销。老 DataModule（PS_REGISTER_EXTENSION/IWorkspace/Intent）是死代码，已退役。
#
# OBJECT 库：自注册依赖 TU 静态对象的构造函数；静态库会丢弃未被引用的
# 目标文件，导致注册静默失效。
add_library(ps_contrib_dataload OBJECT
    service/DatasetService.cpp service/DatasetService.h service/IDatasetService.h
    commands/DatasetCommands.cpp commands/DatasetCommands.h
    commands/DataImportContribution.cpp commands/DataImportContribution.h
    views/DataExplorerContribution.cpp views/DataExplorerContribution.h
    views/DataExplorerTree.cpp views/DataExplorerTree.h
    views/DataExplorerShared.h
    views/DataDialogs.cpp views/DataDialogs.h
    editors/DataTableEditorProvider.cpp editors/DataTableEditorProvider.h
    editors/DataTableEditorContribution.cpp editors/DataTableEditorContribution.h
    editors/DataFileViewerProvider.cpp editors/DataFileViewerProvider.h
    editors/DataFileViewerContribution.cpp editors/DataFileViewerContribution.h
    editors/DatasetTextModel.h editors/DatasetTextModel.cpp
    editors/DatasetTextModelProvider.h editors/DatasetTextModelProvider.cpp
    workbench/DataWorkbenchContribution.cpp workbench/DataWorkbenchContribution.h
    editors/DatasetTextModelContribution.cpp editors/DatasetTextModelContribution.h
    workbench/FormatDiscoveryContribution.cpp workbench/FormatDiscoveryContribution.h
    io/XlsxWriter.cpp io/XlsxWriter.h
)
# 各分类目录进 include 路径：包内跨分类引用与外部消费者（tests/minimal 组合根）
# 仍按裸文件名 include，目录归位不产生 include 路径噪音。
target_include_directories(ps_contrib_dataload PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/service
    ${CMAKE_CURRENT_SOURCE_DIR}/commands
    ${CMAKE_CURRENT_SOURCE_DIR}/views
    ${CMAKE_CURRENT_SOURCE_DIR}/editors
    ${CMAKE_CURRENT_SOURCE_DIR}/workbench
    ${CMAKE_CURRENT_SOURCE_DIR}/io)
# 数据表格/数据集树用 QTableView/QTreeView（Widgets），但只在 GUI 产物链接；CLI 补链 Widgets 符号不建窗口。
# ps_context/ps_parsers_builtin：data.load 摄取链（编排器 + 内置解析器自注册）。
target_link_libraries(ps_contrib_dataload PUBLIC ps_minimal ps_dataset ps_context ps_parsers_builtin
                      ps_recording ps_data_tablemodel Qt6::Widgets Qt6::Network)
set_target_properties(ps_contrib_dataload PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)

# 表格查看模型（纯 QtCore，懒加载分页）：headless 测试只链它，不拖 Widgets。
add_library(ps_data_tablemodel STATIC editors/DataTableModel.cpp editors/DataTableModel.h)
target_include_directories(ps_data_tablemodel PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/editors)
target_link_libraries(ps_data_tablemodel PUBLIC ps_dataset Qt6::Core)
set_target_properties(ps_data_tablemodel PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
