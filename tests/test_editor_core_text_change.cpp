// 编辑器 common/core 契约验收：textChange（文本变更记录/压缩）+
// text/getPositionOffsetTransformerFromTextModel + misc/indentation + editorColorRegistry。
// 压缩器用例逐条对位基准 textChange.test.ts（simple 1/2、complex1、gen1-6、issue #118041）。
// 只链 Qt6::Core/Gui + ps_test_main + ps_theme，headless 可跑。

#include "editor/common/core/textChange.h"
#include "editor/common/core/text/getPositionOffsetTransformerFromTextModel.h"
#include "editor/common/core/misc/indentation.h"
#include "editor/common/core/editorColorRegistry.h"

#include "editor/common/model.h"
#include "platform/theme/common/colorUtils.h"

#include <QString>

#include <memory>
#include <vector>
#include "doctest/doctest.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::editor;
using namespace nextpilot::plotscope::editor::core;
using namespace nextpilot::plotscope; // foundation::URI 在 TestTextModel 内可见

namespace {
// CHECK 宏下 Position{a, b} 的花括号逗号会被预处理器拆参，且 C++17 禁聚合括号
// 初始化——经 pos() 以花括号构造（对位仓内 Position{a, b} 风格）。
inline Position pos(int line, int col) { return Position{line, col}; }

// ---- 对位基准 textChange.test.ts 的压缩验证框架 ----

struct GenEdit
{
    int offset = 0;
    int length = 0;
    QString text;
};

QString getResultingContent(const QString &initialContent, const std::vector<GenEdit> &edits)
{
    QString content = initialContent;
    for (int i = static_cast<int>(edits.size()) - 1; i >= 0; i--)
    {
        content = content.left(edits[static_cast<size_t>(i)].offset) + edits[static_cast<size_t>(i)].text +
                  content.mid(edits[static_cast<size_t>(i)].offset + edits[static_cast<size_t>(i)].length);
    }
    return content;
}

std::vector<TextChange> getTextChanges(const QString &initialContent, const std::vector<GenEdit> &edits)
{
    QString content = initialContent;
    std::vector<TextChange> changes;
    changes.reserve(edits.size());
    int deltaOffset = 0;

    for (const GenEdit &edit : edits)
    {
        const int position = edit.offset + deltaOffset;
        const QString oldText = content.mid(position, edit.length);

        content = content.left(position) + edit.text + content.mid(position + edit.length);

        changes.emplace_back(edit.offset, oldText, position, edit.text);

        deltaOffset += edit.text.size() - edit.length;
    }

    return changes;
}

// 对位 assertCompression：压缩结果既能从 initialText 前进到 finalText，也能从 finalText
// 逆回 initialText。
void assertCompression(const QString &initialText, const std::vector<GenEdit> &edit1, const std::vector<GenEdit> &edit2)
{
    const QString tmpText = getResultingContent(initialText, edit1);
    const std::vector<TextChange> chg1 = getTextChanges(initialText, edit1);

    const QString finalText = getResultingContent(tmpText, edit2);
    const std::vector<TextChange> chg2 = getTextChanges(tmpText, edit2);

    const std::vector<TextChange> compressed = compressConsecutiveTextChanges(&chg1, chg2);

    // Check that the compression was correct
    std::vector<GenEdit> compressedDoTextEdits;
    for (const TextChange &change : compressed)
    {
        compressedDoTextEdits.push_back(GenEdit{change.oldPosition, change.oldLength(), change.newText});
    }
    CHECK(getResultingContent(initialText, compressedDoTextEdits) == finalText);

    std::vector<GenEdit> compressedUndoTextEdits;
    for (const TextChange &change : compressed)
    {
        compressedUndoTextEdits.push_back(GenEdit{change.newPosition, change.newLength(), change.oldText});
    }
    CHECK(getResultingContent(finalText, compressedUndoTextEdits) == initialText);
}

// ---- 测试用 ITextModel：向量行模型 ----

class TestTextModel : public ITextModel
{
public:
    explicit TestTextModel(std::vector<QString> lines) : _lines(std::move(lines)) {}

    const foundation::URI &uri() const override
    {
        static foundation::URI u;
        return u;
    }
    int getVersionId() const override { return 1; }
    QString getValue() const override
    {
        QString out;
        for (size_t i = 0; i < _lines.size(); ++i)
        {
            if (i > 0)
                out += QLatin1Char('\n');
            out += _lines[i];
        }
        return out;
    }
    std::unique_ptr<ITextSnapshot> createSnapshot() const override { return nullptr; }
    int getLineCount() const override { return static_cast<int>(_lines.size()); }
    QString getLineContent(int lineNumber) const override { return _lines[static_cast<size_t>(lineNumber - 1)]; }
    bool isReadonly() const override { return true; }
    foundation::Event<void> onDidChangeContent() const override { return {}; }
    foundation::Event<void> onWillDispose() const override { return {}; }
    void dispose() override {}

private:
    std::vector<QString> _lines;
};

// ---- 测试用 IColorTheme：无主题覆盖（defaults 直落） ----

// IColorTheme 的唯一声明在 platform/theme/common/themeService.h（对位 themeService.ts:43）；
// label()/getTokenStyleMetadata() 是该接口的基准成员，测试桩给空实现。
class FixedTestTheme : public nextpilot::plotscope::workbench::IColorTheme
{
public:
    explicit FixedTestTheme(nextpilot::plotscope::theme::ColorScheme scheme) : _scheme(scheme) {}
    nextpilot::plotscope::theme::ColorScheme type() const override { return _scheme; }
    QString label() const override { return QStringLiteral("fixed-test"); }
    std::optional<QColor> getColor(const nextpilot::plotscope::theme::ColorIdentifier &, bool) const override
    {
        return std::nullopt; // 测试主题无覆盖 → 走 defaults 解析或 id 引用失败
    }
    bool defines(const nextpilot::plotscope::theme::ColorIdentifier &) const override { return false; }
    std::optional<nextpilot::plotscope::workbench::ITokenStyle>
    getTokenStyleMetadata(const QString &, const QStringList &, const QString &) const override
    {
        return std::nullopt;
    }

private:
    nextpilot::plotscope::theme::ColorScheme _scheme;
};

bool sameColor(const std::optional<QColor> &resolved, int r, int g, int b, double alphaF)
{
    if (!resolved.has_value())
    {
        return false;
    }
    // QColor 内部 16 位通道按 alpha 预乘（alpha<1 时 red() 返回预乘值），rgba()
    // 返回非预乘 QRgb，以它做逐通道比较。
    const QRgb rgba = resolved->rgba();
    return qRed(rgba) == r && qGreen(rgba) == g && qBlue(rgba) == b && qFuzzyCompare(qAlpha(rgba) / 255.0, alphaF);
}

} // namespace

TEST_CASE("editor core: textChange 文本变更（属性/序列化/压缩）")
{
    // 属性（textChange.ts:20-35）
    const TextChange replace(10, QStringLiteral("abc"), 12, QStringLiteral("xyz"));
    CHECK(replace.oldLength() == 3);
    CHECK(replace.oldEnd() == 13);
    CHECK(replace.newLength() == 3);
    CHECK(replace.newEnd() == 15);

    // toString 三分支（:38-44）
    CHECK(TextChange(0, QString(), 0, QStringLiteral("h")).toString() == QStringLiteral("(insert@0 \"h\")"));
    CHECK(TextChange(0, QStringLiteral("a\nb"), 0, QString()).toString() == QStringLiteral("(delete@0 \"a\\nb\")"));
    CHECK(TextChange(1, QStringLiteral("old"), 2, QStringLiteral("new")).toString() ==
          QStringLiteral("(replace@1 \"old\" with \"new\")"));

    // write/read roundtrip（issue #118041: unicode character undo bug）
    const QString bom = QString(QChar(0xFEFF));
    const TextChange unicodeChange(428, bom, 428, QString());
    QByteArray buff(unicodeChange.writeSize(), '\0');
    CHECK(unicodeChange.write(buff, 0) == unicodeChange.writeSize());
    std::vector<TextChange> actual;
    TextChange::read(buff, 0, actual);
    REQUIRE(actual.size() == 1);
    CHECK(actual[0].oldPosition == 428);
    CHECK(actual[0].oldText == bom);
    CHECK(actual[0].newPosition == 428);
    CHECK(actual[0].newText.isEmpty());

    // write/read roundtrip：多行替换（含 \r\n 保留）
    const TextChange multi(0, QStringLiteral("ab\r\ncd"), 0, QStringLiteral("x\nye\n"));
    QByteArray buff2(multi.writeSize(), '\0');
    CHECK(multi.write(buff2, 0) == multi.writeSize());
    std::vector<TextChange> actual2;
    TextChange::read(buff2, 0, actual2);
    REQUIRE(actual2.size() == 1);
    CHECK(actual2[0].oldText == multi.oldText);
    CHECK(actual2[0].newText == multi.newText);

    // compressConsecutiveTextChanges：prevEdits 为 null → currEdits 原样返回
    const std::vector<TextChange> curr{TextChange(0, QString(), 0, QStringLiteral("abc"))};
    CHECK(compressConsecutiveTextChanges(nullptr, curr).size() == 1);
    const std::vector<TextChange> empty;
    CHECK(compressConsecutiveTextChanges(&empty, curr).size() == 1);

    // 对位基准 test 'simple 1'
    assertCompression(QString(), {GenEdit{0, 0, QStringLiteral("h")}}, {GenEdit{1, 0, QStringLiteral("e")}});
    // 对位基准 test 'simple 2'
    assertCompression(QStringLiteral("|"), {GenEdit{0, 0, QStringLiteral("h")}}, {GenEdit{2, 0, QStringLiteral("e")}});
    // 对位基准 test 'complex1'
    assertCompression(
        QStringLiteral("abcdefghij"),
        {GenEdit{0, 3, QStringLiteral("qh")}, GenEdit{5, 0, QStringLiteral("1")}, GenEdit{8, 2, QStringLiteral("X")}},
        {GenEdit{1, 0, QStringLiteral("Z")}, GenEdit{3, 3, QStringLiteral("Y")}});
    // 对位基准 test 'gen1'
    assertCompression(QStringLiteral("kxm"), {GenEdit{0, 1, QStringLiteral("tod_neu")}},
                      {GenEdit{1, 2, QStringLiteral("sag_e")}});
    // 对位基准 test 'gen2'
    assertCompression(QStringLiteral("kpb_r_v"), {GenEdit{5, 2, QStringLiteral("a_jvf_l")}},
                      {GenEdit{10, 2, QStringLiteral("w")}});
    // 对位基准 test 'gen3'
    assertCompression(QStringLiteral("slu_w"), {GenEdit{4, 1, QStringLiteral("_wfw")}}, {GenEdit{3, 5, QString()}});
    // 对位基准 test 'gen4'
    assertCompression(QStringLiteral("_e"), {GenEdit{2, 0, QStringLiteral("zo_b")}},
                      {GenEdit{1, 3, QStringLiteral("tra")}});
    // 对位基准 test 'gen5'
    assertCompression(QStringLiteral("ssn_"), {GenEdit{0, 2, QStringLiteral("tat_nwe")}},
                      {GenEdit{2, 6, QStringLiteral("jm")}});
    // 对位基准 test 'gen6'
    assertCompression(QStringLiteral("kl_nru"), {GenEdit{4, 1, QString()}}, {GenEdit{1, 4, QStringLiteral("__ut")}});

    // escapeNewLine（toString 转义路径的直接验证）
    CHECK(escapeNewLine(QStringLiteral("a\r\nb")) == QStringLiteral("a\\r\\nb"));
}

TEST_CASE("editor core: text/getPositionOffsetTransformerFromTextModel 模型转换器")
{
    // "abc" / "def" / "ghi"（总长 12，EOL 按 \n 归一）
    TestTextModel model(std::vector<QString>{QStringLiteral("abc"), QStringLiteral("def"), QStringLiteral("ghi")});

    // ITextModel.getOffsetAt/getPositionAt 默认实现（model.h 增量）直接验证
    CHECK(model.getOffsetAt(pos(1, 1)) == 0);
    CHECK(model.getOffsetAt(pos(1, 4)) == 3);
    CHECK(model.getOffsetAt(pos(2, 2)) == 5);
    CHECK(model.getOffsetAt(pos(3, 4)) == 11);
    CHECK(model.getPositionAt(0).equals(pos(1, 1)));
    CHECK(model.getPositionAt(5).equals(pos(2, 2)));
    CHECK(model.getPositionAt(11).equals(pos(3, 4)));

    // 经 getPositionOffsetTransformerFromTextModel（unique_ptr 承载多态）
    const std::unique_ptr<PositionOffsetTransformerBase> transformer = getPositionOffsetTransformerFromTextModel(model);
    CHECK(transformer->getOffset(pos(2, 2)) == 5);
    CHECK(transformer->getPosition(5).equals(pos(2, 2)));
    // 继承的 getOffsetRange/getRange（positionToOffsetImpl 基类方法）走虚分发
    const OffsetRange range = transformer->getOffsetRange(Range(1, 2, 2, 2));
    CHECK(range.start == 1);
    CHECK(range.endExclusive == 5);
}

TEST_CASE("editor core: misc/indentation 缩进规范化")
{
    // 对位 misc/indentation.ts:40 normalizeIndentation
    // tab 以 indentSize 步进（CursorColumns.nextIndentTabStop）
    CHECK(normalizeIndentation(QStringLiteral("\t\tX"), 4, false) == QStringLiteral("\t\tX"));
    CHECK(normalizeIndentation(QStringLiteral("   X"), 4, false) == QStringLiteral("   X"));  // 3 空格不足一个 tab
    CHECK(normalizeIndentation(QStringLiteral("\t X"), 4, true) == QStringLiteral("     X")); // tab→4 + 1 = 5 空格
    CHECK(normalizeIndentation(QStringLiteral("  a\tb"), 2, false) == QStringLiteral("\ta\tb"));
    // 全空白：firstNonWhitespaceIndex=-1 → 整串视为 whitespace 部分
    CHECK(normalizeIndentation(QStringLiteral("\t"), 4, false) == QStringLiteral("\t"));
    // 非 whitespace 尾部原样保留
    CHECK(normalizeIndentation(QStringLiteral("\t\tabc"), 2, true) == QStringLiteral("    abc"));
}

TEST_CASE("editor core: editorColorRegistry 颜色登记")
{
    using namespace nextpilot::plotscope::theme;

    // 模块加载副作用 → 显式注册（幂等）
    registerEditorCoreColors();
    registerEditorCoreColors();

    ColorRegistry &registry = getColorRegistry();
    const QList<ColorContribution> colors = registry.getColors();

    // 代表性条目存在（对位 editorColorRegistry.ts 各条 id）
    bool sawLineHighlight = false;
    bool sawCursorForeground = false;
    bool sawIndentGuide6 = false;
    bool sawBracketPairGuideActive6 = false;
    bool sawUnicodeHighlightBorder = false;
    for (const ColorContribution &c : colors)
    {
        if (c.id == QStringLiteral("editor.lineHighlightBackground"))
            sawLineHighlight = true;
        if (c.id == QStringLiteral("editorCursor.foreground"))
            sawCursorForeground = true;
        if (c.id == QStringLiteral("editorIndentGuide.background6"))
            sawIndentGuide6 = true;
        if (c.id == QStringLiteral("editorBracketPairGuide.activeBackground6"))
            sawBracketPairGuideActive6 = true;
        if (c.id == QStringLiteral("editorUnicodeHighlight.border"))
            sawUnicodeHighlightBorder = true;
    }
    CHECK(sawLineHighlight);
    CHECK(sawCursorForeground);
    CHECK(sawIndentGuide6);
    CHECK(sawBracketPairGuideActive6);
    CHECK(sawUnicodeHighlightBorder);

    const FixedTestTheme light(ColorScheme::LIGHT);
    const FixedTestTheme dark(ColorScheme::DARK);

    // defaults null（基准 editorLineHighlight = null）
    CHECK(!registry.resolveDefaultColor(QStringLiteral("editor.lineHighlightBackground"), light).has_value());
    CHECK(!registry.resolveDefaultColor(QStringLiteral("editorCursor.background"), light).has_value());

    // Color.black / '#AEAFAD'（light/dark 分支）
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorCursor.foreground"), light), 0, 0, 0, 1.0));
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorCursor.foreground"), dark), 0xAE, 0xAF, 0xAD,
                    1.0));

    // 8 位 hex 基准语义 #RRGGBBAA（非 Qt 的 #AARRGGBB）：editorWhitespace.foreground
    // dark '#e3e4e229' → rgb(0xe3,0xe4,0xe2) alpha=0x29/255
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorWhitespace.foreground"), dark), 0xe3, 0xe4, 0xe2,
                    0x29 / 255.0));
    // editorRangeHighlight light '#fdff0033' → rgb(0xfd,0xff,0x00) alpha=0x33/255
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editor.rangeHighlightBackground"), light), 0xfd, 0xff,
                    0x00, 0x33 / 255.0));
    // '#00000000'（透明）
    CHECK(
        sameColor(registry.resolveDefaultColor(QStringLiteral("editorIndentGuide.background2"), light), 0, 0, 0, 0.0));
    // '#888'（3 位）→ #888888
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorBracketMatch.border"), dark), 0x88, 0x88, 0x88,
                    1.0));
    // Color.fromHex('#000a')（dark）/ '#0007'（light）4 位 #RGBA → alpha = h*17/255
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorUnnecessaryCode.opacity"), dark), 0, 0, 0,
                    0xaa / 255.0));
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorUnnecessaryCode.opacity"), light), 0, 0, 0,
                    0x77 / 255.0));
    // Color.fromHex('#fff').transparent(0.8) → alpha = 1.0 * 0.8；dark 分支基准为 null
    CHECK(!registry.resolveDefaultColor(QStringLiteral("editorUnnecessaryCode.border"), dark).has_value());
    // new Color(new RGBA(0, 122, 204, 0.6))（rulerRangeDefault）
    CHECK(sameColor(registry.resolveDefaultColor(QStringLiteral("editorOverviewRuler.rangeHighlightForeground"), light),
                    0, 122, 204, 0.6));

    // needsTransparency 标志（基准 editorRangeHighlight 第 4 参 true）
    for (const ColorContribution &c : registry.getColors())
    {
        if (c.id == QStringLiteral("editor.rangeHighlightBackground"))
            CHECK(c.needsTransparency);
        if (c.id == QStringLiteral("editor.symbolHighlightBackground"))
            CHECK(c.needsTransparency);
    }
}
