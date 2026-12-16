#include "platform/theme/common/colorUtils.h"

// 1:1 照抄 VSCode 下列 colors 文件的真实 ColorId + 色值：
//   colors/menuColors.ts（menu.*）
//   colors/inputColors.ts（dropdown.* / input.background / button.*）
//   colors/listColors.ts（list.activeSelection* / tree.indentGuidesStroke）
// 本仓 UI 语义（菜单/输入/选中/边框/网格）映射到这些基准真实 id，不引入自造名。

namespace nextpilot::plotscope::theme::colors {
namespace {

ColorDefaults four(const char *light, const char *dark)
{
    return ColorDefaults{ColorValue{QString::fromLatin1(light)}, ColorValue{QString::fromLatin1(dark)}, std::nullopt,
                         std::nullopt};
}

} // namespace

void registerMiscColors()
{
    // dropdown.background (:94) { dark:#3C3C3C, light:white }
    registerColor("dropdown.background", four("#ffffff", "#3C3C3C"), "Dropdown background.");
    // dropdown.foreground (:102) { dark:#F0F0F0, light:foreground(#616161) }
    registerColor("dropdown.foreground", four("#616161", "#F0F0F0"), "Dropdown foreground.");
    // input.background (:20) { dark:#3C3C3C, light:white }
    registerColor("input.background", four("#ffffff", "#3C3C3C"), "Input box background color.");
    // button.foreground (:113) { white }
    registerColor("button.foreground", four("#ffffff", "#ffffff"), "Button foreground color.");
    // list.activeSelectionBackground (:33) { dark:#04395E, light:#0060C0 }
    registerColor("list.activeSelectionBackground", four("#0060C0", "#04395E"),
                  "List/Tree background for the selected item when active.");
    // list.activeSelectionForeground (:37) { white }
    registerColor("list.activeSelectionForeground", four("#ffffff", "#ffffff"),
                  "List/Tree foreground for the selected item when active.");
    // tree.indentGuidesStroke (listColors.ts:130) { dark:#585858, light:#a9a9a9 }
    registerColor("tree.indentGuidesStroke", four("#a9a9a9", "#585858"), "Stroke color for tree indentation guides.");
    // tree.inactiveIndentGuidesStroke (listColors.ts:134)
    // { transparent(tree.indentGuidesStroke, 0.4) } → 等效 8 位 hex（alpha 0x66 ≈ 0.4）。
    registerColor("tree.inactiveIndentGuidesStroke", four("#a9a9a966", "#58585866"),
                  "Tree stroke color for the indentation guides that are not active.");

    // window.activeBorder / window.inactiveBorder (workbench/common/theme.ts:916/923)
    // 基准 light/dark 默认 null：Windows/macOS 有 DWM/原生窗口描边兜底。本仓 Workbench 是
    // Qt frameless（SARibbon UseRibbonFrame，无 DWM 等效层），浅色主题下整窗与桌面背景
    // 融合（浅色主题下），故补默认色（等效 DWM 描边灰）；基准 hc 口径为 contrastBorder，本仓
    // 无 hc 主题不展开。基准语义见 layout.ts:795-820：激活用 active、失焦用 inactive
    // （missing 时回退 active）、fullscreen 不画。
    registerColor("window.activeBorder", four("#c8c8c8", "#444444"),
                  "The color used for the border of the window when it is active on macOS or Linux. Requires custom "
                  "title bar style and custom or hidden window controls on Linux.");
    registerColor("window.inactiveBorder", four("#c8c8c8", "#444444"),
                  "The color used for the border of the window when it is inactive on macOS or Linux. Requires custom "
                  "title bar style and custom or hidden window controls on Linux.");

    // TextMate token scope 色（对位 VSCode Dark+/Light+ 内置 theme 的 tokenColors）。
    // scope 名 keyword/string/comment/... 是基准 TextMate scope 原名，色值为基准内置主题色。
    registerColor("keyword", four("#0000FF", "#569CD6"), "keyword scope (Dark+/Light+).");
    registerColor("string", four("#A31515", "#CE9178"), "string scope (Dark+/Light+).");
    registerColor("comment", four("#008000", "#6A9955"), "comment scope (Dark+/Light+).");
    registerColor("number", four("#098658", "#B5CEA8"), "number scope (Dark+/Light+).");
    registerColor("preprocessor", four("#AF00DB", "#C586C0"), "preprocessor scope (Dark+/Light+).");
    registerColor("heading", four("#800000", "#569CD6"), "heading scope (Dark+/Light+).");
    registerColor("emphasis", four("#1F2329", "#E6E8EB"), "emphasis scope (Dark+/Light+).");
    registerColor("section", four("#267F99", "#4EC9B0"), "section scope (Dark+/Light+).");
    // VSCode dark_plus/light_plus 内置 theme 的语义 scope 色（对位
    // entity.name.type / entity.name.function / variable 的 tokenColors）。
    registerColor("type", four("#267F99", "#4EC9B0"), "type scope (Dark+/Light+).");
    registerColor("function", four("#795E26", "#DCDCAA"), "function scope (Dark+/Light+).");
    registerColor("variable", four("#001080", "#9CDCFE"), "variable scope (Dark+/Light+).");
}

} // namespace nextpilot::plotscope::theme::colors
