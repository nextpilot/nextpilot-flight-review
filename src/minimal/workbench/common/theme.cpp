#include "workbench/common/theme.h"
#include "platform/theme/common/colorUtils.h" // registerColor / ColorDefaults（platform 提供的机制）

// 1:1 照抄 VSCode `vs/workbench/common/theme.ts` 的边框类真实 ColorId + 默认色值：
//   panel.border            (:PANEL_BORDER)    { dark/light: #808080 35% 透明 }
//   editorGroup.border      (:EDITOR_GROUP_BORDER) { dark:#444444, light:#E7E7E7 }
//   tab.border              (:TAB_BORDER)      { dark:#252526, light:#F3F3F3 }
//   tab.selectedBorderTop   (:TAB_SELECTED_BORDER_TOP) { dark:focusBorder, light:focusBorder }
// 区域底色：
//   sideBar.background            { dark:#252526, light:#F3F3F3 }
//   activityBar.background        { dark:#333333, light:#F8F8F8 }
//   panel.background              { 派生自 editor.background: dark:#1E1E1E, light:#ffffff }
//   editorGroupHeader.tabsBackground { dark:#252526, light:#F3F3F3 }
// 基准 hcDark/hcLight 一律是 contrastBorder，本仓无高对比 scheme，保留字段不填值。
//
// 归位说明：基准该文件在 workbench/common/theme.ts，颜色是模块顶层 `export const X =
// registerColor(...)`——谁 import 谁注册，workbench 色表由 workbench 层自己注册，platform
// 只提供 registerColor 机制（colorRegistry.ts）。本文件对位该落位：编译进 ps_workbench_theme，
// 由 WorkbenchThemeService 装配期调用 registerWorkbenchColors()（对位模块加载即注册），
// 不再由 platform/theme 的 ensureBuiltinColors() 聚合——那是 platform 反向依赖 workbench。
//
// 术语沿用基准原名：这些 id 是 VSCode 的边框语义位，不是自造名。

namespace nextpilot::plotscope::theme::colors {
namespace {

ColorDefaults four(const char *light, const char *dark)
{
    return ColorDefaults{ColorValue{QString::fromLatin1(light)}, ColorValue{QString::fromLatin1(dark)}, std::nullopt,
                         std::nullopt};
}

} // namespace

void registerWorkbenchColors()
{
    // 调试暂停行底色（1:1 照抄 vs/workbench/contrib/debug/browser/callStackEditorContribution.ts:24/25
    // 的 registerColor；基准在模块顶层注册，本仓按 workbench 色表聚合注册——与其它 workbench 色同一落位）。
    //   editor.stackFrameHighlightBackground        { dark:#ffff0033, light:#ffff6673 }
    //   editor.focusedStackFrameHighlightBackground { dark:#7abd7a4d, light:#cee7ce73 }
    // 基准色值是 CSS #RRGGBBAA；Qt QColor 8 位 hex 是 #AARRGGBB，故改写成 #AARRGGBB。
    registerColor("editor.stackFrameHighlightBackground", four("#73FFFF66", "#33FFFF00"),
                  "Background color for the highlight of line at the top stack frame position.");
    registerColor("editor.focusedStackFrameHighlightBackground", four("#73CEE7CE", "#4D7ABD7A"),
                  "Background color for the highlight of line at focused stack frame position.");
    // panel.border (workbench/theme.ts PANEL_BORDER) { #808080 35% -> RGBA 0x59 }
    registerColor("panel.border", four("#80808059", "#80808059"),
                  "Panel border color to separate the panel from the editor.");
    // editorGroup.border (:EDITOR_GROUP_BORDER) { dark:#444444, light:#E7E7E7 }
    registerColor("editorGroup.border", four("#E7E7E7", "#444444"),
                  "Color to separate multiple editor groups from each other.");
    // tab.border (:TAB_BORDER) { dark:#252526, light:#F3F3F3 }
    registerColor("tab.border", four("#F3F3F3", "#252526"), "Border around tabs.");
    // tab.selectedBorderTop (:TAB_SELECTED_BORDER_TOP) { dark:focusBorder, light:focusBorder }
    registerColor("tab.selectedBorderTop", four("#0090F1", "#007FD4"), "Border to the top of a selected tab.");

    // 区域底色（workbench/theme.ts 的工作台 part 语义位）。
    // sideBar.background (:SIDE_BAR_BACKGROUND) { dark:#252526, light:#F3F3F3 }
    registerColor("sideBar.background", four("#F3F3F3", "#252526"), "Side bar background color.");
    // activityBar.background (:ACTIVITY_BAR_BACKGROUND) { dark:#333333, light:#F8F8F8 }
    registerColor("activityBar.background", four("#F8F8F8", "#333333"), "Activity bar background color.");
    // panel.background (:PANEL_BACKGROUND) { 派生自 editor.background }
    registerColor("panel.background", four("#ffffff", "#1E1E1E"), "Panel background color.");
    // editorGroupHeader.tabsBackground (:EDITOR_GROUP_HEADER_TABS_BACKGROUND) { dark:#252526, light:#F3F3F3 }
    registerColor("editorGroupHeader.tabsBackground", four("#F3F3F3", "#252526"),
                  "Background color of the editor group title header when tabs are enabled.");
}

} // namespace nextpilot::plotscope::theme::colors
