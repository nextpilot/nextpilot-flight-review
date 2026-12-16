find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_theme：VSCode platform/theme/common 的纯 token 面（无 Widgets、无业务）。
# 业务参数表单/属性面板已迁业务层 uischema。
# 对位 VSCode vs/platform/theme/common：源与头同处 common/，无 include/ 容器。
# IThemeService 读回面也在 common/（无 setTheme）；切换方法属 workbench 层 IWorkbenchThemeService。
add_library(ps_theme STATIC
    common/theme.cpp
    common/theme.h
    # 主题图标渲染（QIcon）属 browser 面，对位 platform/theme/browser/iconsStyleSheet.ts。
    browser/iconsStyleSheet.cpp
    browser/iconsStyleSheet.h
    common/colorUtils.cpp
    common/colorUtils.h
    common/colors/baseColors.cpp
    common/colors/editorColors.cpp
    common/colors/miscColors.cpp
    common/colors/chartsColors.cpp
    # workbench 色表（panel.border 等）归位到 workbench/common/theme.cpp（ps_workbench_theme）；
    # 基准 theme.ts 属 workbench 层，platform 只留 registerColor 机制与 platform 色表。
    common/iconRegistry.cpp
    common/iconRegistry.h
    ../../editor/common/languages/supports/tokenization.cpp
    ../../editor/common/languages/supports/tokenization.h
)
target_include_directories(ps_theme PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# iconRegistry 用 QIcon（QtGui）：对位 vs/platform/theme/common/iconRegistry.ts 的
# 图标贡献注册面；base::IDisposable 来自 ps_foundation（INTERFACE，无链接产物）。
target_link_libraries(ps_theme PUBLIC Qt6::Core Qt6::Gui ps_foundation ps_base_browser)
set_target_properties(ps_theme PROPERTIES AUTOMOC ON)
