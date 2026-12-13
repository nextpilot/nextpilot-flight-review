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
}

} // namespace nextpilot::plotscope::theme::colors
