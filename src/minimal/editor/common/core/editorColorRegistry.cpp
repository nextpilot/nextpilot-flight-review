// 对位基准 1.148.0 src/vs/editor/common/core/editorColorRegistry.ts（逐条对位）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 载体差异登记：
//   1) 基准模块顶层副作用注册 → C++ registerEditorCoreColors() 显式调用（见 editorColorRegistry.h）。
//   2) 基准 Color/RGBA（base/common/color.ts 自研值类型）→ QColor 承载：
//      - Color.black/white/lightgrey → QColor(Qt::black/white/lightGray)；
//      - new Color(new RGBA(r, g, b, a))（a∈[0,1]）→ QColor(r,g,b).setAlphaF(a)；
//      - Color.fromHex(...) 支持 #RGB/#RGBA/#RRGGBB/#RRGGBBAA（后位为 alpha），
//        Qt 原生只支持 #RGB/#RRGGBB/#AARRGGBB，故以 hexColor 助手按基准语义解析；
//      - Color.fromHex(h).transparent(f)（alpha 因子乘法）→ transparented 助手。
//   3) 已注册 ColorId 常量的引用（editorWarningForeground 等）→ ColorValue 以 id 字符串
//      承载（resolveColorValue 对非 '#' 串走 theme.getColor(id)，与基准 ColorIdentifier
//      引用语义一致）。
//   4) registerColor 第 5 参 deprecatedMessage（deprecatedEditorIndentGuides 等条目）
//      裁剪不承载（本仓无 JSON 设置编辑器消费者，colorUtils.h 顶部已登记）。
//   5) 文件尾 registerThemingParticipant（IME 输入区 CSS 注入）不承载：本仓无 CSS 层，
//      该段仅是浏览器侧样式副作用，无契约面。
//   6) nls.localize 键裁剪，description 直录基准英文串（平台先例）。

#include "editor/common/core/editorColorRegistry.h"

#include "platform/theme/common/colorUtils.h"

#include <QColor>

#include <memory>

namespace nextpilot::plotscope::editor::core {

namespace {

using theme::ColorDefaults;
using theme::ColorValue;
using theme::registerColor;

// 对位基准 Color.fromHex（base/common/color.ts）：#RGB/#RGBA/#RRGGBB/#RRGGBBAA，
// alpha 位在尾（基准语义），与 Qt 的 #AARRGGBB 顺序不同，故手工解析。
QColor hexColor(const QString &s)
{
    const auto hexVal = [](QChar c) -> int {
        const ushort u = c.unicode();
        if (u >= '0' && u <= '9')
            return u - '0';
        if (u >= 'a' && u <= 'f')
            return u - 'a' + 10;
        if (u >= 'A' && u <= 'F')
            return u - 'A' + 10;
        return 0;
    };
    QColor out;
    if (s.length() == 4) // #RGB
    {
        out = QColor(hexVal(s[1]) * 17, hexVal(s[2]) * 17, hexVal(s[3]) * 17);
    }
    else if (s.length() == 5) // #RGBA（基准语义：末位 alpha，h*17/255）
    {
        out = QColor(hexVal(s[1]) * 17, hexVal(s[2]) * 17, hexVal(s[3]) * 17);
        out.setAlphaF((hexVal(s[4]) * 17) / 255.0);
    }
    else if (s.length() == 7) // #RRGGBB
    {
        out = QColor(hexVal(s[1]) * 16 + hexVal(s[2]), hexVal(s[3]) * 16 + hexVal(s[4]),
                     hexVal(s[5]) * 16 + hexVal(s[6]));
    }
    else if (s.length() == 9) // #RRGGBBAA（基准语义：后两位 alpha）
    {
        out = QColor(hexVal(s[1]) * 16 + hexVal(s[2]), hexVal(s[3]) * 16 + hexVal(s[4]),
                     hexVal(s[5]) * 16 + hexVal(s[6]));
        out.setAlphaF((hexVal(s[7]) * 16 + hexVal(s[8])) / 255.0);
    }
    return out;
}

// 对位 Color.fromHex(h).transparent(factor)：alpha 因子乘法。
QColor transparented(const QColor &c, double factor)
{
    QColor out = c;
    out.setAlphaF(c.alphaF() * factor);
    return out;
}

// 对位 new Color(new RGBA(r, g, b, a))（a∈[0,1]）。
QColor rgbaColor(int r, int g, int b, double a)
{
    QColor out(r, g, b);
    out.setAlphaF(a);
    return out;
}

// 色值便捷构造。含 alpha 的 hex（#RGBA 4 位 / #RRGGBBAA 8 位，基准语义）必须先经
// hexColor 转成 QColor 再入 defaults：resolveColorValue 对 '#' 串走 QColor(s)，Qt 原生
// 把 8 位按 #AARRGGBB 解析，与基准 #RRGGBBAA 顺序相反（见文件头载体差异 2）。
ColorValue cv(const char *hex)
{
    const QString s = QString::fromLatin1(hex);
    if (s.length() == 5 || s.length() == 9) // #RGBA / #RRGGBBAA：Qt 原生不支持/顺序不同
    {
        return ColorValue{hexColor(s)};
    }
    return ColorValue{s};
}
ColorValue cv(const QColor &c) { return ColorValue{c}; }
// ColorId 引用（基准 import 的已注册常量，如 editorWarningForeground）。
ColorValue cvId(const char *id) { return ColorValue{QString::fromLatin1(id)}; }
std::optional<ColorValue> opt(const char *hex) { return cv(hex); }
std::optional<ColorValue> opt(const QColor &c) { return ColorValue{c}; }
std::optional<ColorValue> optRef(const char *id) { return ColorValue{QString::fromLatin1(id)}; }

ColorDefaults defaults4(const std::optional<ColorValue> &light, const std::optional<ColorValue> &dark,
                        const std::optional<ColorValue> &hcDark, const std::optional<ColorValue> &hcLight)
{
    ColorDefaults d;
    d.light = light;
    d.dark = dark;
    d.hcDark = hcDark;
    d.hcLight = hcLight;
    return d;
}

// 仅 light/dark（hc 裁剪，平台先例）。
ColorDefaults defaults2(const std::optional<ColorValue> &light, const std::optional<ColorValue> &dark)
{
    return defaults4(light, dark, std::nullopt, std::nullopt);
}

} // namespace

void registerEditorCoreColors()
{
    /**
     * Definition of the editor colors
     */
    // editorLineHighlight (:14) { defaults: null }
    registerColor("editor.lineHighlightBackground", std::monostate{},
                  "Background color for the highlight of line at the cursor position.");
    // editorInactiveLineHighlight (:15) { defaults: editorLineHighlight }
    registerColor("editor.inactiveLineHighlightBackground", ColorValue{QString("editor.lineHighlightBackground")},
                  "Background color for the highlight of line at the cursor position when the editor is not focused.");
    // editorLineHighlightBorder (:16) { dark:'#282828', light:'#eeeeee', hcDark:'#f38518', hcLight: contrastBorder }
    registerColor("editor.lineHighlightBorder",
                  defaults4(opt("#eeeeee"), opt("#282828"), opt("#f38518"), optRef("contrastBorder")),
                  "Background color for the border around the line at the cursor position.");
    // editorRangeHighlight (:17) { dark:'#ffffff0b', light:'#fdff0033', needsTransparency: true }
    registerColor(
        "editor.rangeHighlightBackground", defaults4(opt("#fdff0033"), opt("#ffffff0b"), std::nullopt, std::nullopt),
        "Background color of highlighted ranges, like by quick open and find features. The color must not be opaque so as not to hide underlying decorations.",
        true);
    // editorRangeHighlightBorder (:18)
    registerColor("editor.rangeHighlightBorder",
                  defaults4(std::nullopt, std::nullopt, optRef("activeContrastBorder"), optRef("activeContrastBorder")),
                  "Background color of the border around highlighted ranges.");
    // editorSymbolHighlight (:19)
    registerColor(
        "editor.symbolHighlightBackground",
        defaults4(optRef("editor.findMatchHighlightBackground"), optRef("editor.findMatchHighlightBackground"),
                  std::nullopt, std::nullopt),
        "Background color of highlighted symbol, like for go to definition or go next/previous symbol. The color must not be opaque so as not to hide underlying decorations.",
        true);
    // editorSymbolHighlightBorder (:20)
    registerColor("editor.symbolHighlightBorder",
                  defaults4(std::nullopt, std::nullopt, optRef("activeContrastBorder"), optRef("activeContrastBorder")),
                  "Background color of the border around highlighted symbols.");

    // editorCursorForeground (:22)
    registerColor("editorCursor.foreground",
                  defaults4(opt(QColor(Qt::black)), opt("#AEAFAD"), opt(QColor(Qt::white)), opt("#0F4A85")),
                  "Color of the editor cursor.");
    // editorCursorBackground (:23)
    registerColor(
        "editorCursor.background", std::monostate{},
        "The background color of the editor cursor. Allows customizing the color of a character overlapped by a block cursor.");
    // editorMultiCursorPrimaryForeground (:24)
    registerColor("editorMultiCursor.primary.foreground", ColorValue{QString("editorCursor.foreground")},
                  "Color of the primary editor cursor when multiple cursors are present.");
    // editorMultiCursorPrimaryBackground (:25)
    registerColor(
        "editorMultiCursor.primary.background", ColorValue{QString("editorCursor.background")},
        "Color of the primary editor cursor when multiple cursors are present. Allows customizing the color of a character overlapped by a block cursor.");
    // editorMultiCursorSecondaryForeground (:26)
    registerColor("editorMultiCursor.secondary.foreground", ColorValue{QString("editorCursor.foreground")},
                  "Color of secondary editor cursors when multiple cursors are present.");
    // editorMultiCursorSecondaryBackground (:27)
    registerColor("editorMultiCursor.secondary.background", ColorValue{QString("editorCursor.background")},
                  "Color of secondary editor cursors when multiple cursors are present.");
    // editorWhitespaces (:28) { dark:'#e3e4e229', light:'#33333333', hcDark:'#e3e4e229', hcLight:'#CCCCCC' }
    registerColor("editorWhitespace.foreground",
                  defaults4(opt("#33333333"), opt("#e3e4e229"), opt("#e3e4e229"), opt("#CCCCCC")),
                  "Color of whitespace characters in the editor.");
    // editorWordWrapIndicator (:29)
    registerColor("editorWordWrapIndicator.foreground", ColorValue{QString("editorWhitespace.foreground")},
                  "Color of the indicator shown at the end of a soft wrapped line in the editor.");
    // editorLineNumbers (:30)
    registerColor("editorLineNumber.foreground",
                  defaults4(opt("#237893"), opt("#858585"), opt(QColor(Qt::white)), opt("#292929")),
                  "Color of editor line numbers.");

    // deprecatedEditorIndentGuides (:32) { 第 5 参 deprecatedMessage 裁剪（载体差异 4）}
    registerColor("editorIndentGuide.background", ColorValue{QString("editorWhitespace.foreground")},
                  "Color of the editor indentation guides.", false);
    // deprecatedEditorActiveIndentGuides (:33)
    registerColor("editorIndentGuide.activeBackground", ColorValue{QString("editorWhitespace.foreground")},
                  "Color of the active editor indentation guides.", false);

    // editorIndentGuide1 (:35)
    registerColor("editorIndentGuide.background1", ColorValue{QString("editorIndentGuide.background")},
                  "Color of the editor indentation guides (1).");
    // editorIndentGuide2 (:36)
    registerColor("editorIndentGuide.background2", cv("#00000000"), "Color of the editor indentation guides (2).");
    // editorIndentGuide3 (:37)
    registerColor("editorIndentGuide.background3", cv("#00000000"), "Color of the editor indentation guides (3).");
    // editorIndentGuide4 (:38)
    registerColor("editorIndentGuide.background4", cv("#00000000"), "Color of the editor indentation guides (4).");
    // editorIndentGuide5 (:39)
    registerColor("editorIndentGuide.background5", cv("#00000000"), "Color of the editor indentation guides (5).");
    // editorIndentGuide6 (:40)
    registerColor("editorIndentGuide.background6", cv("#00000000"), "Color of the editor indentation guides (6).");

    // editorActiveIndentGuide1 (:42)
    registerColor("editorIndentGuide.activeBackground1", ColorValue{QString("editorIndentGuide.activeBackground")},
                  "Color of the active editor indentation guides (1).");
    // editorActiveIndentGuide2 (:43)
    registerColor("editorIndentGuide.activeBackground2", cv("#00000000"),
                  "Color of the active editor indentation guides (2).");
    // editorActiveIndentGuide3 (:44)
    registerColor("editorIndentGuide.activeBackground3", cv("#00000000"),
                  "Color of the active editor indentation guides (3).");
    // editorActiveIndentGuide4 (:45)
    registerColor("editorIndentGuide.activeBackground4", cv("#00000000"),
                  "Color of the active editor indentation guides (4).");
    // editorActiveIndentGuide5 (:46)
    registerColor("editorIndentGuide.activeBackground5", cv("#00000000"),
                  "Color of the active editor indentation guides (5).");
    // editorActiveIndentGuide6 (:47)
    registerColor("editorIndentGuide.activeBackground6", cv("#00000000"),
                  "Color of the active editor indentation guides (6).");

    // deprecatedEditorActiveLineNumber (:49)
    registerColor(
        "editorActiveLineNumber.foreground",
        defaults4(opt("#0B216F"), opt("#c6c6c6"), optRef("activeContrastBorder"), optRef("activeContrastBorder")),
        "Color of editor active line number", false);
    // editorActiveLineNumber (:50)
    registerColor("editorLineNumber.activeForeground", ColorValue{QString("editorActiveLineNumber.foreground")},
                  "Color of editor active line number");
    // editorDimmedLineNumber (:51)
    registerColor("editorLineNumber.dimmedForeground", std::monostate{},
                  "Color of the final editor line when editor.renderFinalNewline is set to dimmed.");

    // editorRuler (:53)
    registerColor("editorRuler.foreground",
                  defaults4(opt(QColor(Qt::lightGray)), opt("#5A5A5A"), opt(QColor(Qt::white)), opt("#292929")),
                  "Color of the editor rulers.");

    // editorCodeLensForeground (:55)
    registerColor("editorCodeLens.foreground",
                  defaults4(opt("#919191"), opt("#999999"), opt("#999999"), opt("#292929")),
                  "Foreground color of editor CodeLens");

    // editorBracketMatchBackground (:57)
    registerColor("editorBracketMatch.background",
                  defaults4(opt("#0064001a"), opt("#0064001a"), opt("#0064001a"), opt("#0000")),
                  "Background color behind matching brackets");
    // editorBracketMatchBorder (:58)
    registerColor("editorBracketMatch.border",
                  defaults4(opt("#B9B9B9"), opt("#888888"), optRef("contrastBorder"), optRef("contrastBorder")),
                  "Color for matching brackets boxes");
    // editorBracketMatchForeground (:59)
    registerColor("editorBracketMatch.foreground", std::monostate{}, "Foreground color for matching brackets");

    // editorOverviewRulerBorder (:61)
    registerColor("editorOverviewRuler.border",
                  defaults4(opt("#7f7f7f4d"), opt("#7f7f7f4d"), opt("#7f7f7f4d"), opt("#666666")),
                  "Color of the overview ruler border.");
    // editorOverviewRulerBackground (:62)
    registerColor("editorOverviewRuler.background", std::monostate{}, "Background color of the editor overview ruler.");

    // editorGutter (:64)
    registerColor("editorGutter.background", ColorValue{QString("editor.background")},
                  "Background color of the editor gutter. The gutter contains the glyph margins and the line numbers.");

    // editorUnnecessaryCodeBorder (:66)
    registerColor("editorUnnecessaryCode.border",
                  defaults4(std::nullopt, std::nullopt, opt(transparented(hexColor(QStringLiteral("#fff")), 0.8)),
                            optRef("contrastBorder")),
                  "Border color of unnecessary (unused) source code in the editor.");
    // editorUnnecessaryCodeOpacity (:67)
    registerColor(
        "editorUnnecessaryCode.opacity",
        defaults4(opt(hexColor(QStringLiteral("#0007"))), opt(hexColor(QStringLiteral("#000a"))), std::nullopt,
                  std::nullopt),
        "Opacity of unnecessary (unused) source code in the editor. For example, \"#000000c0\" will render the code with 75% opacity. For high contrast themes, use the  'editorUnnecessaryCode.border' theme color to underline unnecessary code instead of fading it out.");

    // ghostTextBorder (:69)
    registerColor("editorGhostText.border",
                  defaults4(std::nullopt, std::nullopt, opt(transparented(hexColor(QStringLiteral("#fff")), 0.8)),
                            opt(transparented(hexColor(QStringLiteral("#292929")), 0.8))),
                  "Border color of ghost text in the editor.");
    // ghostTextForeground (:70)
    registerColor("editorGhostText.foreground",
                  defaults4(opt(hexColor(QStringLiteral("#0007"))), opt(hexColor(QStringLiteral("#ffffff56"))),
                            std::nullopt, std::nullopt),
                  "Foreground color of the ghost text in the editor.");
    // ghostTextBackground (:71)
    registerColor("editorGhostText.background", std::monostate{}, "Background color of the ghost text in the editor.");

    // rulerRangeDefault (:73) const rulerRangeDefault = new Color(new RGBA(0, 122, 204, 0.6));
    const QColor rulerRangeDefault = rgbaColor(0, 122, 204, 0.6);
    // overviewRulerRangeHighlight (:74)
    registerColor(
        "editorOverviewRuler.rangeHighlightForeground", cv(rulerRangeDefault),
        "Overview ruler marker color for range highlights. The color must not be opaque so as not to hide underlying decorations.",
        true);
    // overviewRulerError (:75)
    registerColor("editorOverviewRuler.errorForeground",
                  defaults4(opt(rgbaColor(255, 18, 18, 0.7)), opt(rgbaColor(255, 18, 18, 0.7)),
                            opt(rgbaColor(255, 50, 50, 1.0)), opt("#B5200D")),
                  "Overview ruler marker color for errors.");
    // overviewRulerWarning (:76)
    registerColor("editorOverviewRuler.warningForeground",
                  defaults4(optRef("editorWarning.foreground"), optRef("editorWarning.foreground"),
                            optRef("editorWarning.border"), optRef("editorWarning.border")),
                  "Overview ruler marker color for warnings.");
    // overviewRulerInfo (:77)
    registerColor("editorOverviewRuler.infoForeground",
                  defaults4(optRef("editorInfo.foreground"), optRef("editorInfo.foreground"),
                            optRef("editorInfo.border"), optRef("editorInfo.border")),
                  "Overview ruler marker color for infos.");

    // editorBracketHighlightingForeground1 (:79)
    registerColor("editorBracketHighlight.foreground1",
                  defaults4(opt("#0431FAFF"), opt("#FFD700"), opt("#FFD700"), opt("#0431FAFF")),
                  "Foreground color of brackets (1). Requires enabling bracket pair colorization.");
    // editorBracketHighlightingForeground2 (:80)
    registerColor("editorBracketHighlight.foreground2",
                  defaults4(opt("#319331FF"), opt("#DA70D6"), opt("#DA70D6"), opt("#319331FF")),
                  "Foreground color of brackets (2). Requires enabling bracket pair colorization.");
    // editorBracketHighlightingForeground3 (:81)
    registerColor("editorBracketHighlight.foreground3",
                  defaults4(opt("#7B3814FF"), opt("#179FFF"), opt("#179FFF"), opt("#87CEFA")),
                  "Foreground color of brackets (3). Requires enabling bracket pair colorization.");
    // editorBracketHighlightingForeground4 (:82)
    registerColor("editorBracketHighlight.foreground4", cv("#00000000"),
                  "Foreground color of brackets (4). Requires enabling bracket pair colorization.");
    // editorBracketHighlightingForeground5 (:83)
    registerColor("editorBracketHighlight.foreground5", cv("#00000000"),
                  "Foreground color of brackets (5). Requires enabling bracket pair colorization.");
    // editorBracketHighlightingForeground6 (:84)
    registerColor("editorBracketHighlight.foreground6", cv("#00000000"),
                  "Foreground color of brackets (6). Requires enabling bracket pair colorization.");

    // editorBracketHighlightingUnexpectedBracketForeground (:86)
    registerColor("editorBracketHighlight.unexpectedBracket.foreground",
                  defaults4(opt(rgbaColor(255, 18, 18, 0.8)), opt(rgbaColor(255, 18, 18, 0.8)),
                            opt(rgbaColor(255, 50, 50, 1.0)), opt("#B5200D")),
                  "Foreground color of unexpected brackets.");

    // editorBracketPairGuideBackground1-6 (:88-93)
    registerColor("editorBracketPairGuide.background1", cv("#00000000"),
                  "Background color of inactive bracket pair guides (1). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.background2", cv("#00000000"),
                  "Background color of inactive bracket pair guides (2). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.background3", cv("#00000000"),
                  "Background color of inactive bracket pair guides (3). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.background4", cv("#00000000"),
                  "Background color of inactive bracket pair guides (4). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.background5", cv("#00000000"),
                  "Background color of inactive bracket pair guides (5). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.background6", cv("#00000000"),
                  "Background color of inactive bracket pair guides (6). Requires enabling bracket pair guides.");

    // editorBracketPairGuideActiveBackground1-6 (:95-100)
    registerColor("editorBracketPairGuide.activeBackground1", cv("#00000000"),
                  "Background color of active bracket pair guides (1). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.activeBackground2", cv("#00000000"),
                  "Background color of active bracket pair guides (2). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.activeBackground3", cv("#00000000"),
                  "Background color of active bracket pair guides (3). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.activeBackground4", cv("#00000000"),
                  "Background color of active bracket pair guides (4). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.activeBackground5", cv("#00000000"),
                  "Background color of active bracket pair guides (5). Requires enabling bracket pair guides.");
    registerColor("editorBracketPairGuide.activeBackground6", cv("#00000000"),
                  "Background color of active bracket pair guides (6). Requires enabling bracket pair guides.");

    // editorUnicodeHighlightBorder (:102)
    registerColor("editorUnicodeHighlight.border", ColorValue{QString("editorWarning.foreground")},
                  "Border color used to highlight unicode characters.");
    // editorUnicodeHighlightBackground (:103)
    registerColor("editorUnicodeHighlight.background", ColorValue{QString("editorWarning.background")},
                  "Background color used to highlight unicode characters.");

    // contains all color rules that used to defined in editor/browser/widget/editor.css
    // registerThemingParticipant(...)（:107-115）：IME 输入区背景 CSS 注入——本仓无 CSS 层，
    // 载体差异 5 登记不承载。
}

} // namespace nextpilot::plotscope::editor::core
