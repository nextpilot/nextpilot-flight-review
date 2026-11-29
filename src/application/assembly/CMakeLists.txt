# 组合根（装配层）：完整产品的可执行在这里装配。
# 壳（ps_gui）只链 libs 层；模块/工具箱/解析器的链接清单属于**装配**，不属于壳，
# 因此本文件是仓库里唯一允许出现 ps_module_* / ps_toolbox_* / ps_parser_* 的 gui 侧文件。
# （壳目录 src/application/gui 的 grep 必须为 0，见契约 §11 链接关 / 验收 6。）

# ps_assembly（A1b IKXUTD §1.4）：workbench 服务装配 glue。
# 持有 InstantiationService、把具体 Hub 包成 workbench 接口、注册 3 条 VSCode 服务。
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
    # 壳内置工作台视图装配（A2b 笔2b 第②步）：views 声明 + provider 注册；
    # 只被 gui_main 装配钩子调用，CLI 不引用、不拉入 gui/views 目标文件。
    # 壳内置工作台视图装配·声明半（A2b 笔2b 第②步返工，复审必修 2）：只构造
    # ContributesDoc 调 declare，纯数据无 gui 依赖；provider 注册半在 gui 侧
    # shell/BuiltinViewProviders（ps_assembly 不得 include gui/views）。
    src/BuiltinWorkbenchViews.cpp
)
target_include_directories(ps_assembly PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_assembly PUBLIC
    ps_workbench ps_instantiation ps_host ps_context ps_intent ps_command ps_dataset ps_recording
    ps_registry ps_foundation Qt6::Widgets Qt6::Core)
set_target_properties(ps_assembly PROPERTIES AUTOMOC ON CXX_STANDARD 17)

# 反证开关（A4a）：PS_DISABLE_MODULE 接受分号分隔的 target 名列表，装配时剔除。
# 用途：CI 逐个剔除任一 ps_module_* 后完整产品仍能 build/run——证明模块间无横向依赖、
# 壳不依赖模块。日常构建不设此变量，全模块装配。
set(PS_ASSEMBLY_MODULES
    ps_module_data ps_module_data_gui ps_module_plot ps_module_plot_gui
    ps_module_script ps_module_script_gui ps_module_protocol ps_module_protocol_gui
    ps_module_analysis ps_module_settings ps_module_report ps_module_report_gui
    ps_module_workspace ps_module_workspace_gui)
# 工具箱与解析器同属"业务"，与模块并列受 PS_DISABLE_MODULE 过滤：
# 全剔（13 个模块 + 工具箱/解析器）即得只管骨架的空壳。
set(PS_ASSEMBLY_TOOLBOXES
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_toolbox_automotive_gui
    ps_toolbox_robotics ps_toolbox_gnss
    ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin)
set(PS_PRODUCT_MODULES ${PS_ASSEMBLY_MODULES} ${PS_ASSEMBLY_TOOLBOXES})
if(PS_DISABLE_MODULE)
    foreach(_disabled IN LISTS PS_DISABLE_MODULE)
        list(REMOVE_ITEM PS_PRODUCT_MODULES ${_disabled})
    endforeach()
    message(STATUS "[装配] 反证模式：已剔除业务 [${PS_DISABLE_MODULE}]，参与装配 ${PS_PRODUCT_MODULES}")
endif()


add_executable(plotscope-gui "${CMAKE_SOURCE_DIR}/src/application/gui/gui_main.cpp")
# 装配层对模块的弱依赖：gui_main 里少数"模块呈现层装配钩子"用宏守护，
# 反证剔除该模块时对应 include + 调用被编译掉，完整产品仍可 build（A4a）。
# 每个呈现层钩子配一个守护宏：钩子所在模块被剔除时，gui_main 里的 include 与调用一起编译掉。
foreach(_pair IN ITEMS
        "ps_module_data_gui:PS_HAS_DATA_GUI"
        "ps_module_plot_gui:PS_HAS_PLOT_GUI"
        "ps_module_script_gui:PS_HAS_SCRIPT_GUI"
        "ps_toolbox_automotive_gui:PS_HAS_AUTOMOTIVE_GUI"
        "ps_module_report_gui:PS_HAS_REPORT_GUI")
    string(REPLACE ":" ";" _kv "${_pair}")
    list(GET _kv 0 _target)
    list(GET _kv 1 _macro)
    if("${_target}" IN_LIST PS_PRODUCT_MODULES)
        target_compile_definitions(plotscope-gui PRIVATE ${_macro}=1)
    endif()
endforeach()
target_link_libraries(plotscope-gui PRIVATE
    ps_app
    ps_gui
    # 主题库必须**显式链到可执行文件**：OBJECT 库链 OBJECT 库只传播 usage
    # requirements，不传播目标文件——不显式链则 ThemeManager 的实现不会进二进制。
    ps_gui_theme
    ps_widgets
    # 装配清单：模块 + 工具箱 + 解析器（产品的"业务"全部来自这里）。
    ${PS_PRODUCT_MODULES}
    ps_host ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(plotscope-gui PROPERTIES AUTOMOC ON CXX_STANDARD 17)

ps_deploy_windows_runtime_all()
