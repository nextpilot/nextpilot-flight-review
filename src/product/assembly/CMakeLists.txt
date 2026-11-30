# 组合根（装配层）：完整产品的可执行在这里装配。
# 工作台（ps_gui）只链 libs 层；模块/工具箱/解析器的链接清单属于**装配**，不属于工作台，
# 因此本文件是仓库里唯一允许出现 ps_contrib_* / ps_toolbox_* / ps_parser_* 的 gui 侧文件。
# （工作台目录 src/minimal/workbench/browser 的 grep 必须为 0，见契约 §11 链接关 / 验收 6。）

# ps_assembly（A1b IKXUTD §1.4）：workbench 服务装配 glue。
# 持有 InstantiationService、把业务注册表包成工作台接口、注册 VSCode 服务。
# 只被组合根（ps_app）链接；模块只见 workbench 契约，不见具体 Hub。
add_library(ps_assembly STATIC
    include/WorkbenchAdapters.h
    include/WorkbenchServices.h
    include/SettingsEditorWidget.h
    include/ExtensionService.h
    include/BuiltinWorkbenchViews.h
    src/WorkbenchAdapters.cpp
    src/WorkbenchServices.cpp
    src/ExtensionService.cpp
    src/BuiltinTextEditor.cpp
    src/SettingsEditor.cpp
    # 工作台内置工作台视图装配（A2b 笔2b 第②步）：views 声明 + provider 注册；
    # 只被 gui_main 装配钩子调用，CLI 不引用、不拉入 gui/views 目标文件。
    # 工作台内置工作台视图装配·声明半（A2b 笔2b 第②步返工，复审必修 2）：只构造
    # ContributesDoc 调 declare，纯数据无 gui 依赖；provider 注册半在 gui 侧
    # shell/BuiltinViewProviders（ps_assembly 不得 include gui/views）。
    src/BuiltinWorkbenchViews.cpp
)
target_include_directories(ps_assembly PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_assembly PUBLIC
    ps_workbench ps_instantiation ps_workbench_actions ps_intent ps_commands ps_dataset ps_recording
    ps_actions ps_contributions ps_views ps_product ps_foundation Qt6::Widgets Qt6::Core)
set_target_properties(ps_assembly PROPERTIES AUTOMOC ON CXX_STANDARD 17)

# 反证开关（A4a）：PS_DISABLE_MODULE 接受分号分隔的 target 名列表，装配时剔除。
# 用途：CI 逐个剔除任一 ps_contrib_* 后完整产品仍能 build/run——证明模块间无横向依赖、
# 工作台不依赖模块。日常构建不设此变量，全模块装配。
set(PS_ASSEMBLY_MODULES
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui
    ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui
    ps_contrib_analysis ps_contrib_settings ps_contrib_report ps_contrib_report_gui
    ps_contrib_workspace ps_contrib_workspace_gui)
# 工具箱与解析器同属"业务"，与模块并列受 PS_DISABLE_MODULE 过滤：
# 全剔（13 个模块 + 工具箱/解析器）即得只管骨架的空工作台。
set(PS_ASSEMBLY_TOOLBOXES
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_toolbox_automotive_gui
    ps_toolbox_robotics ps_toolbox_gnss
    ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin)
set(PS_PRODUCT_MODULES ${PS_ASSEMBLY_MODULES} ${PS_ASSEMBLY_TOOLBOXES})

# 工作台模式（默认）：只装配工作台，不链任何业务扩展。
# 目录与代码保持原位，仅不进构建；接回一个扩展就把它在 PS_WORKBENCH_ONLY 的剔除表里去掉。
if(PS_WORKBENCH_ONLY)
    set(PS_PRODUCT_MODULES)
    message(STATUS "[装配] 工作台模式：不装配任何业务扩展（PS_WORKBENCH_ONLY=ON）")
endif()

if(PS_DISABLE_MODULE)
    foreach(_disabled IN LISTS PS_DISABLE_MODULE)
        list(REMOVE_ITEM PS_PRODUCT_MODULES ${_disabled})
    endforeach()
    message(STATUS "[装配] 反证模式：已剔除业务 [${PS_DISABLE_MODULE}]，参与装配 ${PS_PRODUCT_MODULES}")
endif()
# 产品可执行（plotscope-gui）已归 src/code/CMakeLists.txt：GUI 与 CLI 两个入口在 code/ 平级，
# 与 VSCode 的 electron-browser / node 两个入口面对称。装配清单 PS_PRODUCT_MODULES 仍在此声明，
# code 目录晚于本目录处理，可直接读用。
