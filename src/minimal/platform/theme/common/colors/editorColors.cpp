#include "platform/theme/common/colorUtils.h"

// 1:1 照抄 VSCode `vs/platform/theme/common/colors/editorColors.ts` 的 ColorId + 色值。
// 行号色取自 VSCode `vs/editor/common/core/editorColorRegistry.ts` 的
// editorLineNumber.foreground（基准确实登记了此 id，早前注释误判为无）；其余语义沿用
// editor.foreground / editor.selectionBackground 等基准已登记 ColorId，不引入自造名。

namespace nextpilot::plotscope::theme::colors {
namespace {

ColorDefaults four(const char *light, const char *dark)
{
    return ColorDefaults{ColorValue{QString::fromLatin1(light)}, ColorValue{QString::fromLatin1(dark)}, std::nullopt,
                         std::nullopt};
}

} // namespace

void registerEditorColors()
{
    // editor.background (:11) { light:#ffffff, dark:#1E1E1E }
    registerColor("editor.background", four("#ffffff", "#1E1E1E"), "Editor background color.");
    // editorLineNumber.foreground：基准 editorColorRegistry.ts:30 { light:#237893, dark:#858585 }。
    // 行号文字色；行号区背景取 editor.background（与编辑区同底色，对齐 VSCode gutter）。
    registerColor("editorLineNumber.foreground", four("#237893", "#858585"), "Color of editor line numbers.");
    // editor.foreground (:23) { light:#333333, dark:#BBBBBB }
    registerColor("editor.foreground", four("#333333", "#BBBBBB"), "Editor default foreground color.");
    // editor.selectionBackground (:121) { light:#ADD6FF, dark:#264F78 }
    registerColor("editor.selectionBackground", four("#ADD6FF", "#264F78"), "Color of the editor selection.");
    // editor.lineHighlightBackground：基准定义于 vs/editor/common/core/editorColorRegistry.ts:14
    // （默认 null，由 theming participant 按 editor.lineHighlightBorder 派生）。本仓 Scintilla
    // SCI_SETCARETLINEBACK 需实色，取基准 lineHighlightBorder 的 { light:#eeeeee, dark:#282828 }。
    registerColor("editor.lineHighlightBackground", four("#eeeeee", "#282828"),
                  "Background color for the highlight of line at the cursor position.");
    // editorError.foreground (:70) { dark:#F14C4C, light:#E51400 }
    registerColor("editorError.foreground", four("#E51400", "#F14C4C"), "Foreground color of error squigglies.");
    // editorWarning.foreground (:83) { dark:#CCA700, light:#BF8803 }
    registerColor("editorWarning.foreground", four("#BF8803", "#CCA700"), "Foreground color of warning squigglies.");
    // editorInfo.foreground { dark:#3794FF, light:#1a85ff }
    registerColor("editorInfo.foreground", four("#1a85ff", "#3794FF"), "Foreground color of info squigglies.");

    // 括号对彩色化色池：1:1 照抄 editorColorRegistry.ts:79-85 的 ColorId 与色值。
    // 基准色值是 CSS #RRGGBBAA；Qt QColor 的 8 位 hex 是 #AARRGGBB（字节序相反），
    // 故 light 的 #0431FAFF 等须写成 #FF0431FA（alpha=FF、rgb 不变），否则会被解析成近透明。
    // foreground4/5/6 基准为 #00000000（透明）——保留透明，消费侧按基准过滤透明色后取有效池。
    // 本仓 ColorDefaults 仅 light/dark 双值（hc 裁剪），hcDark 的 foreground3 #87CEFA 未单列。
    registerColor("editorBracketHighlight.foreground1", four("#FF0431FA", "#FFD700"),
                  "Foreground color of brackets (1). Requires enabling bracket pair colorization.");
    registerColor("editorBracketHighlight.foreground2", four("#FF319331", "#DA70D6"),
                  "Foreground color of brackets (2). Requires enabling bracket pair colorization.");
    registerColor("editorBracketHighlight.foreground3", four("#FF7B3814", "#179FFF"),
                  "Foreground color of brackets (3). Requires enabling bracket pair colorization.");
    registerColor("editorBracketHighlight.foreground4", four("#00000000", "#00000000"),
                  "Foreground color of brackets (4). Requires enabling bracket pair colorization.");
    registerColor("editorBracketHighlight.foreground5", four("#00000000", "#00000000"),
                  "Foreground color of brackets (5). Requires enabling bracket pair colorization.");
    registerColor("editorBracketHighlight.foreground6", four("#00000000", "#00000000"),
                  "Foreground color of brackets (6). Requires enabling bracket pair colorization.");
    // unexpectedBracket：基准 dark/light rgba(255,18,18,0.8) → #CCF21212（alpha 0.8≈204=CC，Qt #AARRGGBB）。
    registerColor("editorBracketHighlight.unexpectedBracket.foreground", four("#CCF21212", "#CCF21212"),
                  "Foreground color of unexpected brackets.");

    // 面包屑：1:1 照抄 editorColorRegistry.ts:365-378 的 ColorId 与派生结果。
    // 基准 foreground = { light:#616161, dark:#CCCCCC }（baseColors.ts:13，本仓同值）。
    // breadcrumb.foreground = transparent(foreground, 0.8) → #CC616161 / #CCCCCCCC。
    registerColor("breadcrumb.foreground", four("#CC616161", "#CCCCCCCC"), "Color of breadcrumb items.");
    // breadcrumb.background = editorBackground → #ffffff / #1E1E1E。
    registerColor("breadcrumb.background", four("#ffffff", "#1E1E1E"), "Background color of breadcrumb items.");
    // breadcrumb.focusForeground = { light: darken(foreground,0.2), dark: lighten(foreground,0.1) }。
    // Color.darken/lighten 走 HSL：darken= L*(1-0.2)、lighten= L*(1+0.1)，
    // 对 #616161/#CCCCCC 求值 → #4E4E4E / #E0E0E0。
    registerColor("breadcrumb.focusForeground", four("#4E4E4E", "#E0E0E0"), "Color of focused breadcrumb items.");
    registerColor("breadcrumb.activeSelectionForeground", four("#4E4E4E", "#E0E0E0"),
                  "Color of selected breadcrumb items.");
}

} // namespace nextpilot::plotscope::theme::colors
