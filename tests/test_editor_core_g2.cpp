// editor common/core E0 组②契约验收：字符/词分类器 4 文件
// （characterClassifier / wordCharacterClassifier / wordHelper / cursorColumns，
// 对位基准 1.148.0 逐字断言；依赖 base/common 的 charCode/uint/strings 子集同批验收）。
// 只链 Qt6::Core + ps_test_main，headless 可跑。

#include "editor/common/core/characterClassifier.h"
#include "editor/common/core/cursorColumns.h"
#include "editor/common/core/wordCharacterClassifier.h"
#include "editor/common/core/wordHelper.h"

#include "base/common/strings.h"
#include "base/common/uint.h"

#include <QString>

#include <vector>
#include "doctest/doctest.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::editor::core;

namespace {
// 测试用解引用辅助：显式分支证明 optional 非空（clang-tidy bugprone-unchecked-optional-access
// 不理解 doctest 的 REQUIRE(has_value()) 断言，需代码结构上可证明；与 test_editor_core.cpp 同源）。
template <typename T> const T &deref(const std::optional<T> &opt)
{
    if (!opt.has_value())
    {
        throw std::invalid_argument("unexpected empty optional in test");
    }
    return *opt;
}
} // namespace

namespace fstring = nextpilot::plotscope::foundation::strings;

TEST_CASE("editor core: base/common/uint")
{
    // 对位 uint.ts:41 toUint8 / :50 toUint32
    CHECK(nextpilot::plotscope::foundation::toUint8(-1) == 0);
    CHECK(nextpilot::plotscope::foundation::toUint8(256) == 255);
    CHECK(nextpilot::plotscope::foundation::toUint8(42) == 42);
    CHECK(nextpilot::plotscope::foundation::toUint32(-1) == 0);
    CHECK(nextpilot::plotscope::foundation::toUint32(5000000000.0) == 0xFFFFFFFF);
}

TEST_CASE("editor core: base/common/strings 码点与字素")
{
    // 对位 strings.ts:520 computeCodePoint（U+1F600 😀 的代理对）
    const std::u16string emoji = u"\U0001F600a";
    CHECK(fstring::isHighSurrogate(0xD83D));
    CHECK(fstring::isLowSurrogate(0xDE00));
    CHECK(fstring::computeCodePoint(0xD83D, 0xDE00) == 0x1F600);
    // 对位 strings.ts:527 getNextCodePoint
    CHECK(fstring::getNextCodePoint(emoji, 3, 0) == 0x1F600);
    CHECK(fstring::getNextCodePoint(emoji, 3, 2) == u'a');
    // 对位 strings.ts:552 CodePointIterator
    fstring::CodePointIterator cp(emoji);
    CHECK(cp.nextCodePoint() == 0x1F600);
    CHECK(cp.offset() == 2);
    CHECK(cp.nextCodePoint() == u'a');
    CHECK(cp.eol());
    // 对位 strings.ts:589 GraphemeIterator：emoji 是单字素，长度 2；'a' 再占 1
    fstring::GraphemeIterator g(emoji);
    CHECK(g.nextGraphemeLength() == 2);
    CHECK(!g.eol());
    CHECK(g.nextGraphemeLength() == 1);
    CHECK(g.eol());
    // 拼音组合字符：e + U+0301 组合尖音 = 单字素
    const std::u16string acute = u"e\u0301";
    fstring::GraphemeIterator g2(acute);
    CHECK(g2.nextGraphemeLength() == 2);
    // 对位 strings.ts:717 isFullWidthCharacter（CJK 区段）
    CHECK(fstring::isFullWidthCharacter(0x4E00));  // CJK 统一表意
    CHECK(fstring::isFullWidthCharacter(0xFF01));  // 全角 !
    CHECK(!fstring::isFullWidthCharacter(0xFF65)); // 半角片假名重复
    CHECK(!fstring::isFullWidthCharacter(u'a'));
    // 对位 strings.ts:769 isEmojiImprecise
    CHECK(fstring::isEmojiImprecise(0x1F600));
    CHECK(fstring::isEmojiImprecise(0x1F1E6)); // 区域指示
    CHECK(!fstring::isEmojiImprecise(0x4E00));
}

TEST_CASE("editor core: characterClassifier")
{
    // 对位 characterClassifier.ts:11 CharacterClassifier
    CharacterClassifier cc(0);
    CHECK(cc.get(65) == 0);
    cc.set(65, 1);
    CHECK(cc.get(65) == 1);
    cc.set(300, 2); // 非 ASCII 走稀疏 map（对位 :44 _map.set）
    CHECK(cc.get(300) == 2);
    CHECK(cc.get(301) == 0); // 未登记回落默认值
    cc.clear();              // 对位 :55
    CHECK(cc.get(65) == 0);
    CHECK(cc.get(300) == 0);
    // 值经 toUint8 归一（对位 :38-41）
    CharacterClassifier cc2(300);
    CHECK(cc2.get(1) == 255);
    // 对位 characterClassifier.ts:68 CharacterSet
    CharacterSet set;
    CHECK(!set.has(u'$'));
    set.add(u'$');
    CHECK(set.has(u'$'));
    set.clear();
    CHECK(!set.has(u'$'));
}

TEST_CASE("editor core: wordCharacterClassifier")
{
    // 对位 wordCharacterClassifier.ts:25 constructor（分类：分隔符/空白/常规）
    const WordCharacterClassifier classifier(QStringLiteral(".,;"));
    CHECK(classifier.get(u'.') == word_character_class::WordSeparator);
    CHECK(classifier.get(u',') == word_character_class::WordSeparator);
    CHECK(classifier.get(u';') == word_character_class::WordSeparator);
    CHECK(classifier.get(u' ') == word_character_class::Whitespace);  // Space（:39）
    CHECK(classifier.get(u'\t') == word_character_class::Whitespace); // Tab（:40）
    CHECK(classifier.get(u'a') == word_character_class::Regular);
    CHECK(classifier.get(0x4E00) == word_character_class::Regular); // CJK 常规
    // 对位 wordCharacterClassifier.ts:104 getMapForWordSeparators：LRU 缓存（容量 10）
    const auto &a = WordClassifierCache::getMapForWordSeparators(QStringLiteral(".,;"));
    const auto &b = WordClassifierCache::getMapForWordSeparators(QStringLiteral(".,;"));
    CHECK(&a == &b);
    const auto &c = WordClassifierCache::getMapForWordSeparators(QStringLiteral("()[]"));
    CHECK(&a != &c);
    CHECK(c.get(u'(') == word_character_class::WordSeparator);
    CHECK(c.get(u'.') == word_character_class::Regular);
}

TEST_CASE("editor core: wordHelper 正则与词提取")
{
    // 对位 wordHelper.ts:10 USUAL_WORD_SEPARATORS
    CHECK(USUAL_WORD_SEPARATORS == QStringLiteral("`~!@#$%^&*()-=+[{]}\\|;:'\",.<>/?"));
    // 对位 wordHelper.ts:50 DEFAULT_WORD_REGEXP：数字（含浮点）与字母数字
    const auto &defaultRe = DEFAULT_WORD_REGEXP();
    CHECK(defaultRe.isValid());
    {
        // 对位 wordHelper.ts:98 getWordAtText 基本契约
        const QString text = QStringLiteral("foo.bar baz");
        const auto word = getWordAtText(2, defaultRe, text, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("foo"));
        CHECK(deref(word).startColumn == 1);
        CHECK(deref(word).endColumn == 4);
    }
    {
        // 浮点数走第一分组（对位 DEFAULT_WORD_REGEXP 注释）
        const QString text = QStringLiteral("3.14abc");
        const auto word = getWordAtText(5, defaultRe, text, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("3.14abc"));
        CHECK(deref(word).startColumn == 1);
        CHECK(deref(word).endColumn == 8);
    }
    {
        // 列落在分隔符前 → 窗口迭代匹配到左词（对位基准：pos=3 被 "foo"[0,3) 包围）
        const QString text = QStringLiteral("foo.bar");
        const auto word = getWordAtText(4, defaultRe, text, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("foo"));
        CHECK(deref(word).startColumn == 1);
        CHECK(deref(word).endColumn == 4);
    }
    {
        // textOffset 语义：窗口偏移下 1-based 列仍相对原文（wordHelper.ts:148-151）
        const QString text = QStringLiteral("hello world");
        const auto word = getWordAtText(9, defaultRe, text, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("world"));
        CHECK(deref(word).startColumn == 7);
        CHECK(deref(word).endColumn == 12);
    }
    {
        // 超长文本走 maxLen 截窗递归（wordHelper.ts:106-117）
        QString longText;
        for (int i = 0; i < 300; i++)
        {
            longText += QStringLiteral("word ");
        }
        longText += QStringLiteral("target");
        const auto word = getWordAtText(static_cast<int>(longText.size()) + 1, defaultRe, longText, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("target"));
    }
    {
        // 自定义词定义：allowInWords 语义经 createWordRegExp(".$|,;:")（对位 wordHelper.ts:37 形参）
        const QRegularExpression re = createWordRegExp(QStringLiteral(".$|,;:"));
        const QString text = QStringLiteral("a.b");
        const auto word = getWordAtText(1, re, text, 0);
        REQUIRE(word.has_value());
        CHECK(deref(word).word == QStringLiteral("a.b"));
    }
    {
        // setDefaultGetWordAtTextConfig 登记 + disposer 恢复（对位 wordHelper.ts:93 + toDisposable）
        auto rm = setDefaultGetWordAtTextConfig(IGetWordAtTextConfig{10, 2, 50});
        CHECK(defaultGetWordAtTextConfigs().front().maxLen == 10);
        rm();
        CHECK(defaultGetWordAtTextConfigs().front().maxLen == 1000);
    }
}

TEST_CASE("editor core: cursorColumns 可视列")
{
    // 对位 cursorColumns.ts 头注释的 tabSize=4 示例
    const QString line = QStringLiteral("\t\tText");
    // 对位 cursorColumns.ts 头注释（column 为字符间隙位置，textLen=column-1）
    CHECK(CursorColumns::visibleColumnFromColumn(line, 5, 4) == 10);
    CHECK(CursorColumns::visibleColumnFromColumn(line, 4, 4) == 9);
    CHECK(CursorColumns::visibleColumnFromColumn(line, 3, 4) == 8);
    CHECK(CursorColumns::visibleColumnFromColumn(line, 2, 4) == 4);
    CHECK(CursorColumns::visibleColumnFromColumn(line, 1, 4) == 0);
    // 对位 cursorColumns.ts:122 nextRenderTabStop（0-based）
    CHECK(CursorColumns::nextRenderTabStop(0, 4) == 4);
    CHECK(CursorColumns::nextRenderTabStop(1, 4) == 4);
    CHECK(CursorColumns::nextRenderTabStop(4, 4) == 8);
    // 对位 cursorColumns.ts:138 prevRenderTabStop
    CHECK(CursorColumns::prevRenderTabStop(0, 4) == 0);
    CHECK(CursorColumns::prevRenderTabStop(5, 4) == 4);
    CHECK(CursorColumns::prevRenderTabStop(8, 4) == 4);
    // 对位 cursorColumns.ts:130/146 indent 变体转发
    CHECK(CursorColumns::nextIndentTabStop(1, 4) == 4);
    CHECK(CursorColumns::prevIndentTabStop(5, 4) == 4);
    // 对位 cursorColumns.ts:61 toStatusbarColumn：Tab 记 1（Col 显示列）
    // Tab 走 nextRenderTabStop、其余 +1（对位 cursorColumns.ts:61-79），末尾 +1
    CHECK(CursorColumns::toStatusbarColumn(QStringLiteral("\t\tText"), 5, 4) == 11);
    CHECK(CursorColumns::toStatusbarColumn(QStringLiteral("\t\tText"), 4, 4) == 10);
    CHECK(CursorColumns::toStatusbarColumn(QStringLiteral("abc"), 2, 4) == 2);
    // 对位 cursorColumns.ts:83 columnFromVisibleColumn（可视列→列，含宽字符双向）
    CHECK(CursorColumns::columnFromVisibleColumn(line, 0, 4) == 1);
    CHECK(CursorColumns::columnFromVisibleColumn(line, 4, 4) == 2);
    CHECK(CursorColumns::columnFromVisibleColumn(line, 8, 4) == 3);
    CHECK(CursorColumns::columnFromVisibleColumn(line, 9, 4) == 4);
    CHECK(CursorColumns::columnFromVisibleColumn(line, 100, 4) == 7); // 走完整串 → length+1（"\t\tText" 共 6 码元）
    // 全角字符记 2 列（对位 _nextVisibleColumn 全角分支）
    const QString cjk = QStringLiteral("中文ab");
    CHECK(CursorColumns::visibleColumnFromColumn(cjk, 3, 4) == 4);
    CHECK(CursorColumns::visibleColumnFromColumn(cjk, 5, 4) == 6);
}
