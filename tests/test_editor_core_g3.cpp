// editor common/core E0 组③契约验收：编辑描述层（editOperation + edits/ 6 文件）
// 与 abstractText 链（positionToOffsetImpl / positionToOffset / abstractText），
// 含 base/common 的 errors/arrays/arraysFind/assert/strings 依赖子集。
// 对位基准 1.148.0 逐字断言；只链 Qt6::Core + ps_test_main，headless 可跑。

#include "editor/common/core/editOperation.h"
#include "editor/common/core/edits/arrayEdit.h"
#include "editor/common/core/edits/edit.h"
#include "editor/common/core/edits/lengthEdit.h"
#include "editor/common/core/edits/lineEdit.h"
#include "editor/common/core/edits/stringEdit.h"
#include "editor/common/core/edits/textEdit.h"
#include "editor/common/core/text/abstractText.h"
#include "editor/common/core/text/positionToOffset.h"

#include "base/common/arrays.h"
#include "base/common/arraysFind.h"
#include "base/common/assert.h"
#include "base/common/errors.h"
#include "base/common/strings.h"

#include <QString>

#include <vector>
#include "doctest/doctest.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::editor::core;
namespace fstring = nextpilot::plotscope::foundation::strings;
namespace farray = nextpilot::plotscope::foundation;

namespace {
// 测试用解引用辅助：显式分支证明 optional 非空（与 test_editor_core.cpp 同源）。
template <typename T> const T &deref(const std::optional<T> &opt)
{
    if (!opt.has_value())
    {
        throw std::invalid_argument("unexpected empty optional in test");
    }
    return *opt;
}

// 防误用哨兵：touches 的非相交分支需要一个合法的不相交 LineEdit。
LineEdit nonTouchingEdit()
{
    return LineEdit(
        std::vector<LineReplacement>{LineReplacement(LineRange(10, 11), std::vector<QString>{QStringLiteral("x")})});
}
} // namespace

TEST_CASE("editor core: base/common 依赖子集（strings/arrays/assert/errors）")
{
    // 对位 strings.ts:469 commonPrefixLength / :486 commonSuffixLength
    CHECK(fstring::commonPrefixLength(QStringLiteral("foobar"), QStringLiteral("foozar")) == 3);
    CHECK(fstring::commonSuffixLength(QStringLiteral("foobar"), QStringLiteral("foobaz")) == 0); // 'r' 与 'z' 不同
    CHECK(fstring::commonSuffixLength(QStringLiteral("foobar"), QStringLiteral("winbar")) == 3); // 公共后缀 "bar"
    CHECK(fstring::commonPrefixLength(QStringLiteral("abc"), QStringLiteral("xyz")) == 0);

    // 对位 strings.ts:259 splitLines（\r\n|\r|\n）
    const std::vector<QString> lines = fstring::splitLines(QStringLiteral("a\r\nb\rc\nd"));
    CHECK(lines.size() == 4);
    CHECK(lines[0] == QStringLiteral("a"));
    CHECK(lines[3] == QStringLiteral("d"));

    // 对位 arrays.ts:947 sumBy / :174 groupAdjacentBy
    const std::vector<int> nums = {1, 2, 3};
    CHECK(farray::sumBy(nums, [](const int &v) { return v * 2; }) == 12);
    const std::vector<int> gaps = {1, 2, 5, 6, 10};
    const auto groups = farray::groupAdjacentBy(gaps, [](const int &a, const int &b) { return b - a == 1; });
    CHECK(groups.size() == 3);
    CHECK(groups[0].size() == 2);
    CHECK(groups[2].size() == 1);

    // 对位 arrays.ts:691 compareBy / :710 numberComparator
    auto byAbs = farray::compareBy<int, int>([](const int &v) { return v < 0 ? -v : v; },
                                             [](const int &a, const int &b) { return a - b; });
    CHECK(byAbs(-3, 2) > 0);

    // 对位 arraysFind.ts:69 findLastIdxMonotonous（二分，谓词单调）
    const std::vector<int> mono = {0, 10, 20, 30};
    CHECK(farray::findLastIdxMonotonous(mono, [](const int &v) { return v <= 25; }) == 2);
    CHECK(farray::findLastIdxMonotonous(mono, [](const int &v) { return v <= -1; }) == -1);

    // 对位 assert.ts:78 checkAdjacentItems
    CHECK(farray::checkAdjacentItems(nums, [](const int &a, const int &b) { return a < b; }));
    CHECK_FALSE(
        farray::checkAdjacentItems(std::vector<int>{1, 3, 2}, [](const int &a, const int &b) { return a < b; }));

    // 对位 errors.ts:348 BugIndicatingError：默认消息
    bool caught = false;
    try
    {
        throw farray::BugIndicatingError();
    }
    catch (const farray::BugIndicatingError &e)
    {
        caught = std::string(e.what()) == "An unexpected bug occurred.";
    }
    CHECK(caught);

    // 对位 assert.ts:44 assert：失败抛 BugIndicatingError（消息前缀 Assertion Failed:）
    bool assertCaught = false;
    try
    {
        (farray::assert)(false, QStringLiteral("test"));
    }
    catch (const farray::BugIndicatingError &e)
    {
        assertCaught = std::string(e.what()).find("Assertion Failed: test") != std::string::npos;
    }
    CHECK(assertCaught);
}

TEST_CASE("editor core: edits/edit BaseEdit 结构与不变量")
{
    // 对位 edit.ts:11 构造校验：必须不重叠且已排序
    bool sortedCaught = false;
    try
    {
        LengthEdit create_unsorted(std::vector<LengthReplacement>{LengthReplacement(OffsetRange(10, 12), 0),
                                                                  LengthReplacement(OffsetRange(0, 2), 0)});
    }
    catch (const farray::BugIndicatingError &)
    {
        sortedCaught = true;
    }
    CHECK(sortedCaught);

    // 对位 edit.ts:223 isEmpty / :227 getLengthDelta / :231 getNewDataLength
    const LengthEdit e = LengthEdit::replace(OffsetRange(2, 5), 7);
    CHECK_FALSE(e.isEmpty());
    CHECK(e.getLengthDelta() == 4);
    CHECK(e.getNewDataLength(10) == 14);

    // 对位 edit.ts:235 applyToOffset / :251 applyToOffsetRange / :258 applyInverseToOffset
    const StringEdit se =
        StringEdit::create(std::vector<StringReplacement>{StringReplacement(OffsetRange(0, 3), QStringLiteral("hello")),
                                                          StringReplacement(OffsetRange(6, 8), QStringLiteral("X"))});
    // "abc def gh"（长10）→ "hello defX gh"（长12）
    CHECK(se.applyToOffset(0) == 0);  // 落在 [0,3) 内 → 替换起点 + 累计增量 0
    CHECK(se.applyToOffset(1) == 0);  // 同上
    CHECK(se.applyToOffset(3) == 5);  // 越过第一处（delta+2）→ 3+2；第二处起点 6 > 3 提前 break
    CHECK(se.applyToOffset(6) == 8);  // 落在 [6,8) 内 → 起点 6 + 累计 2
    CHECK(se.applyToOffset(9) == 10); // 9 + (5-3) + (1-2) = 10
    CHECK(se.applyToOffsetRange(OffsetRange(0, 9)).equals(OffsetRange(0, 10)));
    CHECK(se.applyInverseToOffset(3) == 0);  // 3 落在 "hello"（[0,5)）内 → 返回替换区起点 0
    CHECK(se.applyInverseToOffset(5) == 3);  // "hello" 末尾 → 原文替换区终点
    CHECK(se.applyInverseToOffset(10) == 9); // 10 - (5-3) - (1-2) = 9

    // 对位 edit.ts:278 applyToOffsetOrUndefined：落在编辑内 → nullopt
    CHECK_FALSE(se.applyToOffsetOrUndefined(1).has_value());
    CHECK(deref(se.applyToOffsetOrUndefined(3)) == 5);

    // 对位 edit.ts:206 getNewRanges
    const std::vector<OffsetRange> newRanges = se.getNewRanges();
    CHECK(newRanges.size() == 2);
    CHECK(newRanges[0].equals(OffsetRange(0, 5)));
    CHECK(newRanges[1].equals(OffsetRange(8, 9)));

    // 对位 edit.ts:216 getJoinedReplaceRange
    CHECK(deref(se.getJoinedReplaceRange()).equals(OffsetRange(0, 8)));

    // 对位 edit.ts:64 normalize：移除空替换、合并相触
    const StringEdit messy = StringEdit::create(std::vector<StringReplacement>{
        StringReplacement(OffsetRange(0, 0), QString()), StringReplacement(OffsetRange(0, 2), QStringLiteral("ab")),
        StringReplacement(OffsetRange(2, 4), QStringLiteral("cd"))});
    const StringEdit normalized = messy.normalize();
    CHECK(normalized.replacements.size() == 1);
    CHECK(normalized.replacements[0].newText == QStringLiteral("abcd"));
    CHECK(normalized.equals(StringEdit::single(StringReplacement(OffsetRange(0, 4), QStringLiteral("abcd")))));

    // 对位 edit.ts:101 compose：other.apply(this.apply(s0)) = this.compose(other).apply(s0)
    const QString s0 = QStringLiteral("abcdefghij");
    const StringEdit e1 = StringEdit::replace(OffsetRange(2, 4), QStringLiteral("XY"));
    const StringEdit e2 = StringEdit::replace(OffsetRange(4, 6), QStringLiteral("Z"));
    const QString expected = e2.apply(e1.apply(s0));
    CHECK(e1.compose(e2).apply(s0) == expected);

    // 对位 edit.ts:187 decomposeSplit
    const auto [e1d, e2d] = e1.decomposeSplit([](const StringReplacement &r) { return r.replaceRange.start < 3; });
    CHECK(e1d.replacements.size() == 1);
    CHECK(e2d.replacements.size() == 0);
}

TEST_CASE("editor core: edits/lengthEdit 长度编辑")
{
    // 对位 lengthEdit.ts:31 insert / :35 delete / :27 replace
    const LengthEdit ins = LengthEdit::insert(3, 5);
    CHECK(ins.replacements.size() == 1);
    CHECK(ins.replacements[0].replaceRange.equals(OffsetRange(3, 3)));
    CHECK(ins.replacements[0].newLength == 5);

    const LengthEdit del = LengthEdit::delete_(OffsetRange(2, 6));
    CHECK(del.replacements[0].newLength == 0);

    // 对位 lengthEdit.ts:50 inverse
    const LengthEdit e = LengthEdit::create(std::vector<LengthReplacement>{LengthReplacement(OffsetRange(0, 2), 5),
                                                                           LengthReplacement(OffsetRange(3, 4), 1)});
    const LengthEdit inv = e.inverse();
    CHECK(inv.replacements[0].replaceRange.equals(OffsetRange(0, 5)));
    CHECK(inv.replacements[0].newLength == 2);
    CHECK(inv.replacements[1].replaceRange.equals(OffsetRange(6, 7)));
    CHECK(inv.replacements[1].newLength == 1);

    // 对位 lengthEdit.ts:67 applyArray
    const std::vector<QString> arr = {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
                                      QStringLiteral("d")};
    const std::vector<QString> applied = ins.applyArray(arr, QStringLiteral("fill"));
    CHECK(applied.size() == 9); // 4 + 5（插入）
    CHECK(applied[0] == QStringLiteral("a"));
    CHECK(applied[2] == QStringLiteral("c"));
    CHECK(applied[3] == QStringLiteral("fill"));
    CHECK(applied[7] == QStringLiteral("fill"));
    CHECK(applied[8] == QStringLiteral("d"));

    // 对位 lengthEdit.ts:119 tryJoinTouching（相触合并）
    const auto joined =
        deref(LengthReplacement(OffsetRange(0, 2), 3).tryJoinTouching(LengthReplacement(OffsetRange(2, 4), 1)));
    CHECK(joined.replaceRange.equals(OffsetRange(0, 4)));
    CHECK(joined.newLength == 4);

    // 对位 lengthEdit.ts:39 static compose
    const LengthEdit composed =
        LengthEdit::compose(std::vector<LengthEdit>{LengthEdit::insert(0, 2), LengthEdit::insert(0, 3)});
    CHECK(composed.getNewDataLength(0) == 5);
}

TEST_CASE("editor core: edits/arrayEdit 数组编辑")
{
    // 对位 arrayEdit.ts:40 apply
    const std::vector<QString> data = {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
                                       QStringLiteral("d")};
    const ArrayEdit<QString> e =
        ArrayEdit<QString>::replace(OffsetRange(1, 3), std::vector<QString>{QStringLiteral("x"), QStringLiteral("y")});
    const std::vector<QString> applied = e.apply(data);
    CHECK(applied.size() == 4);
    CHECK(applied[0] == QStringLiteral("a"));
    CHECK(applied[1] == QStringLiteral("x"));
    CHECK(applied[3] == QStringLiteral("d"));

    // 对位 arrayEdit.ts:55 inverse
    const ArrayEdit<QString> inv = e.inverse(data);
    const std::vector<QString> reverted = inv.apply(applied);
    CHECK(reverted.size() == 4);
    CHECK(reverted[1] == QStringLiteral("b"));

    // 对位 arrayEdit.ts:83 tryJoinTouching：拼接 newValue
    const auto joined =
        deref(ArrayReplacement<QString>(OffsetRange(0, 1), {QStringLiteral("p")})
                  .tryJoinTouching(ArrayReplacement<QString>(OffsetRange(1, 2), {QStringLiteral("q")})));
    CHECK(joined.newValue.size() == 2);
    CHECK(joined.newValue[1] == QStringLiteral("q"));

    // 对位 arrayEdit.ts:28 insert / :32 delete_
    const auto ins = ArrayEdit<QString>::insert(2, std::vector<QString>{QStringLiteral("i")});
    CHECK(ins.apply(data).size() == 5);
    CHECK(ins.apply(data)[2] == QStringLiteral("i"));
}

TEST_CASE("editor core: edits/stringEdit 字符串编辑")
{
    // 对位 stringEdit.ts:50 apply
    const StringEdit e =
        StringEdit::create(std::vector<StringReplacement>{StringReplacement(OffsetRange(2, 4), QStringLiteral("XY")),
                                                          StringReplacement(OffsetRange(6, 6), QStringLiteral("!"))});
    CHECK(e.apply(QStringLiteral("abcdefgh")) == QStringLiteral("abXYef!gh"));

    // 对位 stringEdit.ts:82 inverse / :66 inverseOnSlice
    const QString original = QStringLiteral("abcdefgh");
    const StringEdit inv = e.inverse(original);
    CHECK(inv.apply(e.apply(original)) == original);

    // 对位 stringEdit.ts:218 isNeutralOn / :211 replace
    CHECK(e.replacements[0].isNeutralOn(QStringLiteral("cdXY")));
    CHECK_FALSE(e.replacements[0].isNeutralOn(original));
    CHECK(e.replacements[0].replace(QStringLiteral("abcd")) == QStringLiteral("abXY"));

    // 对位 stringEdit.ts:222 removeCommonSuffixPrefix
    const StringReplacement r = StringReplacement(OffsetRange(0, 5), QStringLiteral("hello world"))
                                    .removeCommonSuffixPrefix(QStringLiteral("hello there"));
    CHECK(r.replaceRange.equals(OffsetRange(5, 5)));
    CHECK(r.newText == QStringLiteral(" world"));

    // 对位 stringEdit.ts:241 normalizeEOL
    const QString crlf =
        StringReplacement(OffsetRange(0, 0), QStringLiteral("a\nb\r\nc")).normalizeEOL(QStringLiteral("\r\n")).newText;
    CHECK(crlf == QStringLiteral("a\r\nb\r\nc"));

    // 对位 stringEdit.ts:94 _tryRebase / :90 tryRebase：冲突（相交）→ nullopt
    const StringEdit base = StringEdit::replace(OffsetRange(2, 5), QStringLiteral("XYZ"));
    const StringEdit conflicting = StringEdit::replace(OffsetRange(4, 7), QStringLiteral("Q"));
    CHECK_FALSE(conflicting.tryRebase(base).has_value());
    CHECK(conflicting.rebaseSkipConflicting(base).replacements.empty());

    // 对位 stringEdit.ts:124 非相交 rebase：偏移平移
    const StringEdit after = StringEdit::replace(OffsetRange(8, 9), QStringLiteral("W"));
    const std::optional<StringEdit> rebased = after.tryRebase(base);
    CHECK(rebased.has_value());
    // base [2,5)->"XYZ"（3→3 等长，offset 不变）→ 原区间原样保留
    CHECK(deref(rebased).replacements[0].replaceRange.equals(OffsetRange(8, 9)));

    // 对位 stringEdit.ts:166 normalizeOnSource：e1.apply(source) === e2.apply(source) 时
    // normalizeOnSource 相等。e1=[0,3)->"abcd"，e2=[0,2)->"ab"+[2,3)->"cd"，对 "xyz" 都产出 "abcd"。
    const StringEdit e1 = StringEdit::replace(OffsetRange(0, 3), QStringLiteral("abcd"));
    const StringEdit e2 =
        StringEdit::create(std::vector<StringReplacement>{StringReplacement(OffsetRange(0, 2), QStringLiteral("ab")),
                                                          StringReplacement(OffsetRange(2, 3), QStringLiteral("cd"))});
    CHECK(e1.apply(QStringLiteral("xyz")) == e2.apply(QStringLiteral("xyz")));
    const StringEdit n1 = e1.normalizeOnSource(QStringLiteral("xyz"));
    const StringEdit n2 = e2.normalizeOnSource(QStringLiteral("xyz"));
    CHECK(n1.equals(n2));
    CHECK(n1.equals(StringEdit::replace(OffsetRange(0, 3), QStringLiteral("abcd"))));

    // 对位 stringEdit.ts:294 parse / :275 toJson / :331 fromJson（序列化往返）
    const StringEdit parsed = StringEdit::parse(QStringLiteral("[[2, 12) -> \"fgh\", [14, 20) -> \"qrst\"]"));
    CHECK(parsed.replacements.size() == 2);
    CHECK(parsed.replacements[0].replaceRange.equals(OffsetRange(2, 12)));
    CHECK(parsed.replacements[1].newText == QStringLiteral("qrst"));
    const auto json = e.toJson();
    CHECK(json.size() == 2);
    CHECK(json[0].pos == 2);
    CHECK(json[0].len == 2);
    CHECK(json[0].txt == QStringLiteral("XY"));
    const StringEdit roundTrip = StringEdit::fromJson(json);
    CHECK(roundTrip.equals(e));

    // 对位 stringEdit.ts:350 composeSequentialReplacements（倒序子序列合成）
    const std::vector<StringReplacement> seq = {StringReplacement(OffsetRange(5, 6), QStringLiteral("B")),
                                                StringReplacement(OffsetRange(4, 5), QStringLiteral("A")),
                                                StringReplacement(OffsetRange(1, 2), QStringLiteral("Z"))};
    // 倒序子序列 [5,6)->"B"、[4,5)->"A" 与 [1,2)->"Z" 检测为同一逆序子序列，倒排后 compose
    // → [1,2)->"Z"、[4,5)->"A"、[5,6)->"B"，应用于 "abcdefg" 得 "aZcdABg"（b/e/f 分别被替换）
    const StringEdit composedSeq = StringEdit::composeSequentialReplacements(seq);
    CHECK(composedSeq.apply(QStringLiteral("abcdefg")) == QStringLiteral("aZcdABg"));

    // 对位 stringEdit.ts:423 applyEditsToRanges
    const std::vector<OffsetRange> ranges = {OffsetRange(0, 2), OffsetRange(5, 7), OffsetRange(10, 12)};
    const StringEdit edit = StringEdit::replace(OffsetRange(5, 7), QStringLiteral("abc"));
    const std::vector<OffsetRange> mapped = applyEditsToRanges(ranges, edit);
    CHECK(mapped.size() == 3);
    CHECK(mapped[0].equals(OffsetRange(0, 2)));
    CHECK(mapped[1].equals(OffsetRange(5, 8)));
    CHECK(mapped[2].equals(OffsetRange(11, 13))); // 净 +1 平移

    // 对位 stringEdit.ts:497 VoidEditData / :507 AnnotatedStringEdit（join 语义）
    AnnotatedStringEdit<VoidEditData> annotated =
        AnnotatedStringEdit<VoidEditData>::replace(OffsetRange(0, 2), QStringLiteral("ab"), VoidEditData{});
    const auto joinedAnn =
        deref(AnnotatedStringReplacement<VoidEditData>(OffsetRange(2, 3), QStringLiteral("c"), VoidEditData{})
                  .tryJoinTouching(AnnotatedStringReplacement<VoidEditData>(OffsetRange(3, 4), QStringLiteral("d"),
                                                                            VoidEditData{})));
    CHECK(joinedAnn.newText == QStringLiteral("cd"));

    // 对位 stringEdit.ts:185 mapData / :549 toStringEdit
    const AnnotatedStringEdit<VoidEditData> mappedEdit =
        e.mapData<VoidEditData>([](const StringReplacement &) { return VoidEditData{}; });
    CHECK(mappedEdit.replacements.size() == 2);
    const StringEdit backToStringEdit = mappedEdit.toStringEdit();
    CHECK(backToStringEdit.equals(e));

    // 对位 stringEdit.ts:34 trySwap
    const StringEdit s1 = StringEdit::replace(OffsetRange(0, 3), QStringLiteral("ABC"));
    const StringEdit s2 = StringEdit::replace(OffsetRange(5, 7), QStringLiteral("xy"));
    const auto swapped = deref(BaseStringEdit<StringReplacement, StringEdit>::trySwap(s1, s2));
    // trySwap 语义（stringEdit.ts:34）：返回值 {e1, e2} 中 e1 是被 e1Inv rebased 的原 e2、
    // e2 是被 e1_ rebased 的原 e1（保证 e1.compose(e2) === r.e1.compose(r.e2)）。
    CHECK(swapped.first.replacements.size() == 1);
    CHECK(swapped.first.replacements[0].replaceRange.equals(OffsetRange(5, 7)));
    CHECK(swapped.first.replacements[0].newText == QStringLiteral("xy"));
    CHECK(swapped.second.replacements[0].replaceRange.equals(OffsetRange(0, 3)));
    CHECK(swapped.second.replacements[0].newText == QStringLiteral("ABC"));
}

TEST_CASE("editor core: text/positionToOffset 位置↔偏移")
{
    // 对位 positionToOffsetImpl.ts:75 PositionOffsetTransformer
    const PositionOffsetTransformer t(QStringLiteral("abc\r\ndef\nghi"));

    // 3 行（CRLF 折行、LF 折行）：行内偏移表
    CHECK(t.getOffset(Position{1, 1}) == 0);
    CHECK(t.getOffset(Position{1, 4}) == 3); // 行1 长 3
    CHECK(t.getOffset(Position{2, 1}) == 5); // \r\n 之后
    CHECK(t.getOffset(Position{2, 2}) == 6);
    CHECK(t.getOffset(Position{3, 1}) == 9); // \n 之后
    CHECK(t.getOffset(Position{3, 2}) == 10);

    // 对位 positionToOffsetImpl.ts:139 getPosition（反向）
    CHECK(t.getPosition(0).equals(Position{1, 1}));
    CHECK(t.getPosition(5).equals(Position{2, 1}));
    CHECK(t.getPosition(10).equals(Position{3, 2}));

    // 对位 positionToOffsetImpl.ts:155 getLineLength / :150 textLength
    CHECK(t.getLineLength(1) == 3);
    CHECK(t.getLineLength(2) == 3);
    CHECK(t.textLength().lineCount == 2);
    CHECK(t.textLength().columnCount == 3);

    // 对位 positionToOffsetImpl.ts:120 _validatePosition：越界钳制
    CHECK(t.getOffset(Position{0, 0}) == 0);   // 行 <1 → (1,1)
    CHECK(t.getOffset(Position{99, 1}) == 12); // 行越界 → 末行末（(4,4)：9+3=12）
    CHECK(t.getOffset(Position{1, 99}) == 3);  // 列越界 → 行尾+1
}

TEST_CASE("editor core: text/abstractText 文本抽象")
{
    // 对位 abstractText.ts:110 StringText
    const StringText s(QStringLiteral("hello\nworld"));
    CHECK(s.getValueOfRange(Range(1, 1, 1, 6)) == QStringLiteral("hello"));
    CHECK(s.getValueOfRange(Range(2, 1, 2, 4)) == QStringLiteral("wor"));
    CHECK(s.length().lineCount == 1);
    CHECK(s.length().columnCount == 5);

    // 对位 abstractText.ts:41 getTransformer（StringText 返回缓存实例）
    const PositionOffsetTransformer t1 = s.getTransformer();
    const PositionOffsetTransformer t2 = s.getTransformer();
    CHECK(t1.text == t2.text);

    // 对位 abstractText.ts:48 getLineAt / :52 getLines / :35 getLineLength
    CHECK(s.getLineAt(1) == QStringLiteral("hello"));
    CHECK(s.getLineAt(2) == QStringLiteral("world"));
    const auto sl = s.getLines();
    CHECK(sl.size() == 2);
    CHECK(s.getLineLength(2) == 5);

    // 对位 abstractText.ts:19 endPositionExclusive / :23 lineRange
    CHECK(s.endPositionExclusive().equals(Position{2, 6}));
    CHECK(s.lineRange().equals(LineRange(1, 3)));

    // 对位 abstractText.ts:61 equals
    CHECK(s.equals(StringText(QStringLiteral("hello\nworld"))));
    CHECK_FALSE(s.equals(StringText(QStringLiteral("hello"))));

    // 对位 abstractText.ts:101 ArrayText / :69 LineBasedText
    const ArrayText a(std::vector<QString>{QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")});
    CHECK(a.getValueOfRange(Range(2, 1, 2, 4)) == QStringLiteral("two"));
    CHECK(a.getValueOfRange(Range(1, 2, 3, 3)) == QStringLiteral("ne\ntwo\nth"));
    CHECK(a.length().lineCount == 2);
    CHECK(a.getLineLength(3) == 5);

    // 对位 abstractText.ts:31 getValueOfOffsetRange
    CHECK(s.getValueOfOffsetRange(OffsetRange(0, 5)) == QStringLiteral("hello"));
}

TEST_CASE("editor core: edits/textEdit 文本编辑")
{
    // 对位 textEdit.ts:24 replace / :152 applyToString
    const TextEdit e = TextEdit::replace(Range(1, 3, 1, 6), QStringLiteral("XX"));
    CHECK(e.applyToString(QStringLiteral("abcdefghij")) == QStringLiteral("abXXfghij"));

    // 对位 textEdit.ts:28 delete_ / :32 insert
    CHECK(TextEdit::delete_(Range(2, 1, 2, 3)).applyToString(QStringLiteral("ab\ncde\nf")) ==
          QStringLiteral("ab\ne\nf"));
    CHECK(TextEdit::insert(Position{1, 2}, QStringLiteral("Z")).applyToString(QStringLiteral("abc")) ==
          QStringLiteral("aZbc"));

    // 对位 textEdit.ts:50 normalize：合并相触、移除空
    const TextEdit messy(std::vector<TextReplacement>{TextReplacement(Range(1, 1, 1, 2), QStringLiteral("x")),
                                                      TextReplacement(Range(1, 2, 1, 3), QStringLiteral("y")),
                                                      TextReplacement(Range(2, 1, 2, 2), QString())});
    // 第三项 text 为空但区间 [2,1,2,2) 非空 → 基准 isEmpty 要求 range 与 text 同时为空，不移除
    CHECK(messy.normalize().replacements.size() == 2);
    CHECK(messy.normalize().replacements[0].text == QStringLiteral("xy"));

    // 对位 textEdit.ts:63 mapPosition：替换 [1,3,1,6)->"abc"（原文 "123456" → "12abc456"）
    const TextEdit mapEdit = TextEdit::replace(Range(1, 3, 1, 6), QStringLiteral("abc"));
    // 位置 (1,4)、(1,5) 在替换区内部 → 扩为替换后区间 Range(1,3,1,6)
    const std::variant<Position, Range> mapped = mapEdit.mapPosition(Position{1, 4});
    const Range r = std::get<Range>(mapped);
    CHECK(r.equalsRange(Range(1, 3, 1, 6)));
    // 位置 (1,6) 恰为替换终点 → 平移到新文本 "abc" 之后 (1,6)
    const Position pEnd = std::get<Position>(mapEdit.mapPosition(Position{1, 6}));
    CHECK(pEnd.equals(Position{1, 6}));
    // 位置 (1,7) 在替换区之后 → 列平移 +（3-3）= 0（等长换 3 字符）
    const Position pAfter = std::get<Position>(mapEdit.mapPosition(Position{1, 7}));
    CHECK(pAfter.equals(Position{1, 7}));

    // 对位 textEdit.ts:157 inverse / :162 getNewRanges
    const StringText doc(QStringLiteral("abcdefghij"));
    const TextEdit inv = e.inverse(doc);
    CHECK(inv.applyToString(e.applyToString(QStringLiteral("abcdefghij"))) == QStringLiteral("abcdefghij"));

    // 对位 textEdit.ts:217 compose：other.applyToString(this.applyToString(s0)) = this.compose(other).applyToString(s0)
    const TextEdit t1 = TextEdit::replace(Range(1, 3, 1, 4), QStringLiteral("XY"));
    const TextEdit t2 = TextEdit::replace(Range(1, 4, 1, 5), QStringLiteral("Z"));
    const QString s0 = QStringLiteral("123456");
    CHECK(t1.compose(t2).applyToString(s0) == t2.applyToString(t1.applyToString(s0)));

    // 对位 textEdit.ts:19 fromStringEdit（StringEdit ↔ TextEdit 往返）
    const StringEdit se = StringEdit::replace(OffsetRange(2, 5), QStringLiteral("XY"));
    const TextEdit te = TextEdit::fromStringEdit(se, doc);
    CHECK(te.replacements.size() == 1);
    CHECK(te.replacements[0].range.equalsRange(Range(1, 3, 1, 6)));
    CHECK(te.replacements[0].text == QStringLiteral("XY"));
    const StringEdit seBack = doc.getTransformer().getStringEdit(te);
    CHECK(seBack.equals(se));

    // 对位 textEdit.ts:646 joinReplacements
    const StringText doc2(QStringLiteral("one\ntwo\nthree"));
    const TextReplacement joined = TextReplacement::joinReplacements(
        std::vector<TextReplacement>{
            TextReplacement(Range(1, 2, 1, 4), QStringLiteral("NE")),
            TextReplacement(Range(2, 2, 2, 4), QStringLiteral("WO")),
        },
        doc2);
    CHECK(joined.range.equalsRange(Range(1, 2, 2, 4)));
    // gap = (1,4)→(2,2) 的原文 = "\nt"（含 line2 首字符 't'）→ "NE" + "\nt" + "WO"
    CHECK(joined.text == QStringLiteral("NE\ntWO"));

    // 对位 textEdit.ts:686 equals / :682 isEmpty
    CHECK(TextReplacement(Range(1, 1, 1, 2), QStringLiteral("a"))
              .equals(TextReplacement(Range(1, 1, 1, 2), QStringLiteral("a"))));
    CHECK(TextReplacement(Range(1, 1, 1, 1), QString()).isEmpty());

    // 对位 textEdit.ts:690 toSingleEditOperation / editOperation.ts:29 EditOperation
    const ISingleEditOperation op = TextReplacement(Range(1, 1, 1, 2), QStringLiteral("a")).toSingleEditOperation();
    CHECK(op.range.equalsRange(Range(1, 1, 1, 2)));
    CHECK(op.text.has_value() && *op.text == QStringLiteral("a"));

    const ISingleEditOperation insOp = EditOperation::insert(Position{1, 1}, QStringLiteral("x"));
    CHECK(insOp.forceMoveMarkers.has_value() && *insOp.forceMoveMarkers);
    const ISingleEditOperation delOp = EditOperation::delete_(Range(1, 1, 1, 2));
    CHECK_FALSE(delOp.text.has_value());
    const ISingleEditOperation repOp = EditOperation::replace(Range(1, 1, 1, 2), std::nullopt);
    CHECK_FALSE(repOp.text.has_value());
    const ISingleEditOperation repMoveOp = EditOperation::replaceMove(Range(1, 1, 1, 2), QStringLiteral("y"));
    CHECK(repMoveOp.text.has_value());
    CHECK(repMoveOp.forceMoveMarkers.has_value() && *repMoveOp.forceMoveMarkers);

    // 对位 textEdit.ts:705 extendToCoverRange / :715 extendToFullLine
    const AbstractText &at = doc2;
    const TextReplacement ext =
        TextReplacement(Range(2, 2, 2, 3), QStringLiteral("X")).extendToCoverRange(Range(1, 1, 3, 2), at);
    // plusRange 终点取 lexicographic 最大：max((2,3),(3,2)) = (3,2)（range.ts:184）
    CHECK(ext.range.equalsRange(Range(1, 1, 3, 2)));
    CHECK(ext.text == QStringLiteral("one\ntXo\nt")); // 前 "one\nt" + "X" + 后 "o\nt"
    const TextReplacement full = TextReplacement(Range(2, 2, 2, 3), QStringLiteral("X")).extendToFullLine(at);
    CHECK(full.range.equalsRange(Range(2, 1, 2, 4))); // line2 "two" 长 3 → 终列 4
    CHECK(full.text == QStringLiteral("tXo"));

    // 对位 textEdit.ts:731 removeCommonPrefix / :744 removeCommonSuffix
    // 原文区间文本 "hell"，替换文本 "hello"：公共前缀 4 → 起点推进到 (1,5)，残留 "o"
    const TextReplacement pc = TextReplacement(Range(1, 1, 1, 5), QStringLiteral("hello"))
                                   .removeCommonPrefix(StringText(QStringLiteral("hell world")));
    CHECK(pc.range.equalsRange(Range(1, 5, 1, 5)));
    CHECK(pc.text == QStringLiteral("o"));
}

TEST_CASE("editor core: edits/lineEdit 行编辑")
{
    // 对位 lineEdit.ts:287 LineReplacement 构造 / :195 apply
    const LineEdit e(std::vector<LineReplacement>{
        LineReplacement(LineRange(2, 3), std::vector<QString>{QStringLiteral("TWO'"), QStringLiteral("THREE'")})});
    const std::vector<QString> lines = {QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three"),
                                        QStringLiteral("four")};
    const std::vector<QString> applied = e.apply(lines);
    CHECK(applied.size() == 5);
    CHECK(applied[0] == QStringLiteral("one"));
    CHECK(applied[1] == QStringLiteral("TWO'"));
    CHECK(applied[4] == QStringLiteral("four"));

    // 对位 lineEdit.ts:88 getNewLineRanges / :98 mapLineNumber / :110 mapLineRange
    const std::vector<LineRange> newRanges = e.getNewLineRanges();
    CHECK(newRanges.size() == 1);
    CHECK(newRanges[0].equals(LineRange(2, 4)));
    CHECK(e.mapLineNumber(1) == 1);
    CHECK(e.mapLineNumber(2) == 2);
    CHECK(e.mapLineNumber(3) == 4);
    CHECK(e.mapLineRange(LineRange(2, 4)).equals(LineRange(2, 5)));

    // 对位 lineEdit.ts:221 inverse / mapBackLineRange
    const LineEdit inv = e.inverse(lines);
    CHECK(inv.replacements.size() == 1);
    CHECK(inv.replacements[0].lineRange.equals(LineRange(2, 4)));
    CHECK(inv.replacements[0].newLines.size() == 1);
    CHECK(inv.replacements[0].newLines[0] == QStringLiteral("two"));
    CHECK(e.mapBackLineRange(LineRange(2, 4), lines).equals(LineRange(2, 3)));

    // 对位 lineEdit.ts:292 toSingleTextEdit（替换跨行）
    const ArrayText at(std::vector<QString>{QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")});
    const LineReplacement lr(LineRange(1, 3), std::vector<QString>{QStringLiteral("ONE"), QStringLiteral("TWO")});
    const TextReplacement te = lr.toSingleTextEdit(at);
    CHECK(te.range.equalsRange(Range(1, 1, 2, 4)));
    CHECK(te.text == QStringLiteral("ONE\nTWO"));

    // 对位 lineEdit.ts:347 toSingleEdit（行编辑 ↔ 偏移编辑）
    const StringReplacement sr = lr.toSingleEdit(at);
    // getOffset(Position{2,4}) = 4+3 = 7（替换 "one\ntwo"，末行 '\n' 保留）
    CHECK(sr.replaceRange.equals(OffsetRange(0, 7)));
    CHECK(sr.newText == QStringLiteral("ONE\nTWO"));

    // 对位 lineEdit.ts:238 fromSingleTextEdit（最小化裁剪：首尾行无删除时收缩区间）
    const LineReplacement fromTe = LineReplacement::fromSingleTextEdit(te, at);
    CHECK(fromTe.lineRange.equals(LineRange(1, 3)));
    CHECK(fromTe.newLines.size() == 2);
    // 纯行替换（行首到行尾）→ 收缩为 [2,3)
    const LineReplacement minimal =
        LineReplacement::fromSingleTextEdit(TextReplacement(Range(2, 1, 2, 4), QStringLiteral("TWO!")), at);
    CHECK(minimal.lineRange.equals(LineRange(2, 3)));
    CHECK(minimal.newLines.size() == 1);

    // 对位 lineEdit.ts:52 createFromUnsorted
    const LineEdit unsorted = LineEdit::createFromUnsorted(
        std::vector<LineReplacement>{LineReplacement(LineRange(3, 4), std::vector<QString>{QStringLiteral("3")}),
                                     LineReplacement(LineRange(1, 2), std::vector<QString>{QStringLiteral("1")})});
    CHECK(unsorted.replacements[0].lineRange.startLineNumber == 1);

    // 对位 lineEdit.ts:124 touches / :128 rebase
    CHECK(e.touches(LineEdit(
        std::vector<LineReplacement>{LineReplacement(LineRange(2, 3), std::vector<QString>{QStringLiteral("x")})})));
    CHECK_FALSE(e.touches(nonTouchingEdit()));

    // 对位 lineEdit.ts:84 serialize / :19 deserialize（往返）
    const SerializedLineEdit data = e.serialize();
    CHECK(data.size() == 1);
    CHECK(data[0].startLineNumber == 2);
    CHECK(data[0].endLineNumber == 3);
    const LineEdit back = LineEdit::deserialize(data);
    CHECK(back.replacements.size() == 1);
    CHECK(back.replacements[0].lineRange.equals(e.replacements[0].lineRange));
    CHECK(back.replacements[0].newLines == e.replacements[0].newLines);

    // 对位 lineEdit.ts:365 removeCommonSuffixPrefixLines：首行 "one" 与原文行1 相同裁前缀，
    // 尾行 "two" 与原文行2 相同裁后缀
    const LineReplacement trim =
        LineReplacement(LineRange(1, 3),
                        std::vector<QString>{QStringLiteral("one"), QStringLiteral("X"), QStringLiteral("two")})
            .removeCommonSuffixPrefixLines(at);
    CHECK(trim.lineRange.equals(LineRange(2, 2)));
    CHECK(trim.newLines.size() == 1);
    CHECK(trim.newLines[0] == QStringLiteral("X"));

    // 对位 lineEdit.ts:23 fromStringEdit（StringEdit → LineEdit 链路）
    const StringEdit se = StringEdit::replace(OffsetRange(4, 7), QStringLiteral("ON\nTW\nTH"));
    const LineEdit le = LineEdit::fromStringEdit(se, at);
    CHECK(le.replacements.size() == 1);
    // 偏移 [4,7) = 行2 的 [1,4)（"two"）→ 行区间 [2,3)，替换文本 3 行
    CHECK(le.replacements[0].lineRange.equals(LineRange(2, 3)));
    // 往返：LineEdit → StringEdit
    const StringEdit seBack = le.toEdit(at);
    CHECK(seBack.apply(at.getValue()) == se.apply(at.getValue()));
}
