# ps_base_browser：VSCode base/browser 的 UI 基件。
# 只放与平台无关的纯控件；任何 platform/workbench 依赖都不许进来。
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

add_library(ps_base_browser STATIC
    ../../workbench/browser/parts/compositeBar.cpp
    ../../workbench/browser/parts/compositeBar.h
    ui/actionbar/actionbar.cpp
    ui/actionbar/actionbar.h
    # 面包屑通用控件（对位基准 base/browser/ui/breadcrumbs/breadcrumbsWidget.ts）：
    # Widget + Picker（基准内的 BreadcrumbsOutlinePicker）+ 符号路径逻辑，取色靠注入回调，
    # 不反向依赖 workbench/editor service（对位基准 CSS 外部着色）。
    ui/breadcrumbs/breadcrumbsWidget.cpp
    ui/breadcrumbs/breadcrumbsWidget.h
    # breadcrumbsModel.h 归位 workbench/browser/parts/editor（基准 breadcrumbsModel.ts）。
    # Qt 适配特例（基准没有对应物）：ThemeIcon 在 VSCode 由 CSS 着色，Qt 侧只能烘焙成 QIcon。
    ui/themeIconRenderer.cpp
    ui/themeIconRenderer.h
)
# iconRegistry 归属 platform/theme（对位 vs/platform/theme/common/iconRegistry.ts），
# 已从 base/browser 移出；空目录 ui/iconRegistry 一并撤销。
target_include_directories(ps_base_browser PUBLIC
    ${CMAKE_SOURCE_DIR}/src/minimal
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/actionbar)
target_link_libraries(ps_base_browser PUBLIC Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_base_browser PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
