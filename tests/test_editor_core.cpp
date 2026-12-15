// Editor common/core E0 契约验收（VSCode 1.148.0 组①纯数据结构 13 文件）。
// doctest 驱动，只链 Qt6::Core + ps_test_main，headless 可跑。
// 对位基准：
//   2d/point.ts / 2d/size.ts / 2d/rect.ts
//   ranges/offsetRange.ts / ranges/lineRange.ts / ranges/columnRange.ts /
//   ranges/rangeSingleLine.ts / ranges/rangeMapping.ts
//   misc/eolCounter.ts / misc/rgba.ts / misc/textModelDefaults.ts
//   text/textLength.ts / stringBuilder.ts
#include "editor/common/core/2d/point.h"
#include "editor/common/core/2d/rect.h"
#include "editor/common/core/2d/size.h"
#include "editor/common/core/misc/eolCounter.h"
#include "editor/common/core/misc/rgba.h"
#include "editor/common/core/misc/textModelDefaults.h"
#include "editor/common/core/range.h"
#include "editor/common/core/ranges/columnRange.h"
#include "editor/common/core/ranges/lineRange.h"
#include "editor/common/core/ranges/offsetRange.h"
#include "editor/common/core/ranges/rangeMapping.h"
#include "editor/common/core/ranges/rangeSingleLine.h"
#include "editor/common/core/stringBuilder.h"
#include "editor/common/core/text/textLength.h"

#include <QString>

#include <limits>
#include <vector>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::editor::core;

namespace {
// 测试用解引用辅助：显式分支证明 optional 非空（clang-tidy bugprone-unchecked-optional-access
// 不理解 doctest 的 CHECK(has_value()) 断言，需代码结构上可证明）。
template <typename T> const T &deref(const std::optional<T> &opt)
{
    if (!opt.has_value())
    {
        throw std::invalid_argument("unexpected empty optional in test");
    }
    return *opt;
}
} // namespace

namespace {
// Rect 基准无 equals（rect.ts），按四字段比较。
bool rectEq(const Rect &a, const Rect &b)
{
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}
// Point 基准只提供 static equals（point.ts:8）。
bool pointEq(const Point &a, const Point &b) { return Point::equals(a, b); }
} // namespace

TEST_CASE("editor core: 2d/point")
{
    // 对位 point.ts:14 add / :17 deltaX / :20 deltaY / :33 subtract / :36 scale
    Point p(1, 2);
    CHECK(p.add(Point(3, 4)).x == 4);
    CHECK(p.add(Point(3, 4)).y == 6);
    CHECK(p.deltaX(5).x == 6);
    CHECK(p.deltaY(-2).y == 0);
    CHECK(p.subtract(Point(1, 1)).y == 1);
    CHECK(p.scale(3).y == 6);
    // 对位 point.ts:45 withThreshold
    const Point t = Point(20, -20).withThreshold(5);
    CHECK(t.x == 15);
    CHECK(t.y == -15);
    const Point t2 = Point(3, -3).withThreshold(5);
    CHECK(t2.isZero());
    // 对位 point.ts:42 isZero / :8 static equals / :22 toString
    CHECK(Point(0, 0).isZero());
    CHECK(Point::equals(Point(1, 2), Point(1, 2)));
    CHECK(Point(1, 2).toString() == QStringLiteral("(1,2)"));
}

TEST_CASE("editor core: 2d/size")
{
    // 对位 size.ts:15 add / :18 deltaX / :21 deltaY / :33 subtract / :36 scale /
    // :39 scaleWidth / :48 transpose / :51 toDimension
    Size2D s(10, 20);
    CHECK(Size2D::equals(s.add(Size2D(1, 1)), Size2D(11, 21)));
    CHECK(Size2D::equals(s.deltaX(5), Size2D(15, 20)));
    CHECK(Size2D::equals(s.deltaY(5), Size2D(10, 25)));
    CHECK(Size2D::equals(s.subtract(Size2D(1, 2)), Size2D(9, 18)));
    CHECK(Size2D::equals(s.scale(2), Size2D(20, 40)));
    CHECK(Size2D::equals(s.scaleWidth(3), Size2D(30, 20)));
    CHECK(Size2D::equals(s.transpose(), Size2D(20, 10)));
    CHECK(Size2D(4, 9).toDimension().width == 4);
    CHECK(Size2D(4, 9).toDimension().height == 9);
    CHECK(s.toString() == QStringLiteral("(10,20)"));
    CHECK(Size2D(0, 0).isZero());
}

TEST_CASE("editor core: 2d/rect")
{
    // 对位 rect.ts:9 fromPoint / :13 fromPoints / :17 fromPointSize / :21
    // fromLeftTopRightBottom / :25 fromLeftTopWidthHeight / :29 fromRanges
    Rect r = Rect::fromLeftTopWidthHeight(1, 2, 3, 4);
    CHECK(r.width() == 3);
    CHECK(r.height() == 4);
    CHECK(rectEq(Rect::fromPoint(Point(5, 6)), Rect(5, 6, 5, 6)));
    CHECK(rectEq(Rect::fromPoints(Point(0, 0), Point(2, 3)), Rect(0, 0, 2, 3)));
    CHECK(rectEq(Rect::fromPointSize(Point(1, 1), Point(2, 3)), Rect(1, 1, 3, 4)));
    CHECK(rectEq(Rect::fromLeftTopRightBottom(0, 0, 4, 5), Rect(0, 0, 4, 5)));
    CHECK(rectEq(Rect::fromRanges(OffsetRange(1, 3), OffsetRange(4, 7)), Rect(1, 4, 3, 7)));
    // 对位 rect.ts:33 hull
    CHECK(rectEq(Rect::hull({Rect(0, 0, 2, 2), Rect(5, 5, 7, 8)}), Rect(0, 0, 7, 8)));
    // 对位 rect.ts:52/55 构造校验（BugIndicatingError）
    CHECK_THROWS_AS(Rect(3, 0, 1, 2), std::invalid_argument);
    CHECK_THROWS_AS(Rect(0, 3, 2, 1), std::invalid_argument);
    // 对位 rect.ts:59-95 withMargin 三重载
    CHECK(rectEq(Rect(1, 1, 4, 4).withMargin(1), Rect(0, 0, 5, 5)));
    CHECK(rectEq(Rect(1, 1, 4, 4).withMargin(2, 3), Rect(-2, -1, 7, 6)));
    CHECK(rectEq(Rect(1, 1, 4, 4).withMargin(1, 2, 3, 4), Rect(-3, 0, 6, 7)));
    // 对位 rect.ts:97/106 intersectVertical/intersectHorizontal
    CHECK(rectEq(Rect(0, 0, 10, 10).intersectVertical(OffsetRange(5, 20)), Rect(0, 5, 10, 10)));
    CHECK(rectEq(Rect(0, 0, 10, 10).intersectHorizontal(OffsetRange(5, 20)), Rect(5, 0, 10, 10)));
    // 对位 rect.ts:120 intersect / :136 unionRect / :143 containsRect / :150 containsPoint
    CHECK(rectEq(deref(Rect(0, 0, 4, 4).intersect(Rect(2, 2, 6, 6))), Rect(2, 2, 4, 4)));
    CHECK(!Rect(0, 0, 1, 1).intersect(Rect(2, 2, 3, 3)).has_value());
    CHECK(rectEq(Rect(0, 0, 4, 4).unionRect(Rect(2, 2, 6, 6)), Rect(0, 0, 6, 6)));
    CHECK(Rect(0, 0, 4, 4).containsRect(Rect(1, 1, 3, 3)));
    CHECK(Rect(0, 0, 4, 4).containsPoint(Point(4, 4)));
    // 对位 rect.ts:281/285 deltaLeft/deltaBottom 与四角
    CHECK(rectEq(Rect(0, 0, 4, 4).deltaLeft(2), Rect(2, 0, 4, 4)));
    CHECK(rectEq(Rect(0, 0, 4, 4).deltaBottom(2), Rect(0, 0, 4, 6)));
    CHECK(pointEq(Rect(1, 2, 3, 4).getLeftBottom(), Point(1, 4)));
    CHECK(pointEq(Rect(1, 2, 3, 4).getRightBottom(), Point(3, 4)));
    CHECK(pointEq(Rect(1, 2, 3, 4).getLeftTop(), Point(1, 2)));
    CHECK(pointEq(Rect(1, 2, 3, 4).getRightTop(), Point(3, 2)));
    // 对位 rect.ts:311-327 水平/垂直 range 与 getSize
    CHECK(Rect(1, 2, 3, 4).getHorizontalRange().equals(OffsetRange(1, 3)));
    CHECK(Rect(1, 2, 3, 4).getVerticalRange().equals(OffsetRange(2, 4)));
    CHECK(rectEq(Rect(1, 2, 3, 4).withHorizontalRange(OffsetRange(0, 5)), Rect(0, 2, 5, 4)));
    CHECK(rectEq(Rect(1, 2, 3, 4).withVerticalRange(OffsetRange(0, 5)), Rect(1, 0, 3, 5)));
    CHECK(Size2D::equals(Rect(1, 2, 3, 4).getSize(), Size2D(2, 2)));
    CHECK(Rect(1, 2, 3, 4).toString() == QStringLiteral("Rect{(1,2), (3,4)}"));
}

TEST_CASE("editor core: ranges/offsetRange")
{
    // 对位 offsetRange.ts:62 构造校验
    CHECK_THROWS_AS(OffsetRange(3, 1), std::invalid_argument);
    // 对位 offsetRange.ts:17 fromTo / :43 tryCreate / :50 ofLength / :54 ofStartAndLength /
    // :58 emptyAt
    OffsetRange r = OffsetRange::fromTo(2, 5);
    CHECK(r.length() == 3);
    CHECK(!OffsetRange::tryCreate(3, 1).has_value());
    CHECK(deref(OffsetRange::tryCreate(1, 3)).equals(OffsetRange(1, 3)));
    CHECK(OffsetRange::ofLength(4).equals(OffsetRange(0, 4)));
    CHECK(OffsetRange::ofStartAndLength(2, 3).equals(OffsetRange(2, 5)));
    CHECK(OffsetRange::emptyAt(7).isEmpty());
    // 对位 offsetRange.ts:72-80 delta 系列
    CHECK(r.delta(1).equals(OffsetRange(3, 6)));
    CHECK(r.deltaStart(1).equals(OffsetRange(3, 5)));
    CHECK(r.deltaEnd(1).equals(OffsetRange(2, 6)));
    // 对位 offsetRange.ts:96/100 contains 系列
    CHECK(r.containsRange(OffsetRange(2, 4)));
    CHECK(!r.containsRange(OffsetRange(2, 6)));
    CHECK(r.contains(2));
    CHECK(!r.contains(5));
    // 对位 offsetRange.ts:108 join / :118 intersect
    CHECK(OffsetRange(0, 3).join(OffsetRange(4, 6)).equals(OffsetRange(0, 6)));
    CHECK(deref(OffsetRange(0, 3).intersect(OffsetRange(2, 6))).equals(OffsetRange(2, 3)));
    CHECK(!OffsetRange(0, 1).intersect(OffsetRange(3, 6)).has_value());
    CHECK(deref(OffsetRange(0, 2).intersect(OffsetRange(2, 4))).isEmpty());
    // 对位 offsetRange.ts:127/137/143/149/153
    CHECK(OffsetRange(0, 3).intersectionLength(OffsetRange(2, 6)) == 1);
    CHECK(OffsetRange(0, 3).intersects(OffsetRange(2, 6)));
    CHECK(!OffsetRange(0, 2).intersects(OffsetRange(2, 4)));
    CHECK(OffsetRange(0, 2).intersectsOrTouches(OffsetRange(2, 4)));
    CHECK(OffsetRange(0, 2).isBefore(OffsetRange(2, 4)));
    CHECK(OffsetRange(2, 4).isAfter(OffsetRange(0, 2)));
    // 对位 offsetRange.ts:157 slice / :161 substring
    const std::vector<int> arr = {10, 20, 30, 40};
    CHECK(r.slice(arr).size() == 2);
    CHECK(r.slice(arr)[0] == 30);
    CHECK(r.substring(QStringLiteral("hello world")) == QStringLiteral("llo"));
    // 对位 offsetRange.ts:169 clip / :182 clipCyclic
    CHECK(OffsetRange(5, 10).clip(20) == 9);
    CHECK(OffsetRange(5, 10).clip(0) == 5);
    CHECK_THROWS_AS(OffsetRange(5, 5).clip(5), std::invalid_argument);
    CHECK(OffsetRange(5, 10).clipCyclic(10) == 5);
    CHECK(OffsetRange(5, 10).clipCyclic(11) == 6);
    CHECK(OffsetRange(5, 10).clipCyclic(4) == 9);
    CHECK_THROWS_AS(OffsetRange(5, 5).clipCyclic(5), std::invalid_argument);
    // 对位 offsetRange.ts:213 joinRightTouching
    CHECK(OffsetRange(5, 10).joinRightTouching(OffsetRange(10, 15)).equals(OffsetRange(5, 15)));
    CHECK_THROWS_AS(OffsetRange(5, 10).joinRightTouching(OffsetRange(11, 15)), std::invalid_argument);
    // 对位 offsetRange.ts:220 withMargin
    CHECK(OffsetRange(5, 10).withMargin(1).equals(OffsetRange(4, 11)));
    CHECK(OffsetRange(5, 10).withMargin(1, 2).equals(OffsetRange(4, 12)));
    // 对位 offsetRange.ts:25 static addRange：乱序并入并合并
    std::vector<OffsetRange> sorted = {OffsetRange(0, 2), OffsetRange(6, 8)};
    OffsetRange::addRange(OffsetRange(1, 7), sorted);
    CHECK(sorted.size() == 1);
    CHECK(sorted[0].equals(OffsetRange(0, 8)));
    // 对位 offsetRange.ts:230 OffsetRangeSet
    OffsetRangeSet set;
    set.addRange(OffsetRange(0, 2));
    set.addRange(OffsetRange(10, 12));
    set.addRange(OffsetRange(1, 4));
    CHECK(set.ranges().size() == 2);
    CHECK(set.ranges()[0].equals(OffsetRange(0, 4)));
    CHECK(set.intersectsStrict(OffsetRange(3, 5)));
    CHECK(set.intersectWithRange(OffsetRange(2, 11)).length() == 3);
    CHECK(set.intersectWithRangeLength(OffsetRange(2, 11)) == 3);
    CHECK(set.length() == 6);
    CHECK(!set.toString().isEmpty());
}

TEST_CASE("editor core: ranges/lineRange")
{
    // 对位 lineRange.ts:92 构造校验
    CHECK_THROWS_AS(LineRange(3, 1), std::invalid_argument);
    // 对位 lineRange.ts:16 ofLength / :20 fromRange / :24 fromRangeInclusive
    CHECK(LineRange::ofLength(2, 3).equals(LineRange(2, 5)));
    CHECK(LineRange::fromRange(Range(1, 1, 4, 5)).equals(LineRange(1, 4)));
    CHECK(LineRange::fromRangeInclusive(Range(1, 1, 4, 5)).equals(LineRange(1, 5)));
    // 对位 lineRange.ts:106/110 contains 系列
    const LineRange r(2, 5);
    CHECK(r.contains(2));
    CHECK(!r.contains(5));
    CHECK(r.containsRange(LineRange(3, 4)));
    CHECK(!r.containsRange(LineRange(3, 6)));
    // 对位 lineRange.ts:124/128/135 delta 系列
    CHECK(r.delta(1).equals(LineRange(3, 6)));
    CHECK(r.deltaLength(1).equals(LineRange(2, 6)));
    CHECK(r.length() == 3);
    // 对位 lineRange.ts:142 join / :157 intersect
    CHECK(LineRange(1, 3).join(LineRange(4, 6)).equals(LineRange(1, 6)));
    CHECK(deref(LineRange(1, 3).intersect(LineRange(2, 6))).equals(LineRange(2, 3)));
    CHECK(!LineRange(1, 2).intersect(LineRange(3, 6)).has_value());
    // 对位 lineRange.ts:166/170/174
    CHECK(!LineRange(1, 2).intersectsStrict(LineRange(2, 6)));
    CHECK(LineRange(1, 3).intersectsStrict(LineRange(2, 6)));
    CHECK(!LineRange(1, 2).intersectsStrict(LineRange(2, 2)));
    CHECK(LineRange(1, 2).intersectsOrTouches(LineRange(2, 3)));
    CHECK(r.equals(LineRange(2, 5)));
    // 对位 lineRange.ts:178/188 toInclusiveRange/toExclusiveRange
    CHECK(deref(r.toInclusiveRange()).equalsRange(Range(2, 1, 4, std::numeric_limits<int>::max())));
    CHECK(!LineRange(2, 2).toInclusiveRange().has_value());
    CHECK(r.toExclusiveRange().equalsRange(Range(2, 1, 5, 1)));
    // 对位 lineRange.ts:209/217 serialize/toOffsetRange
    CHECK(r.serialize() == ISerializedLineRange(2, 5));
    CHECK(LineRange::deserialize(ISerializedLineRange(2, 5)).equals(r));
    CHECK(r.toOffsetRange().equals(OffsetRange(1, 4)));
    // 对位 lineRange.ts:221/231 distanceToRange/distanceToLine
    CHECK(LineRange(1, 3).distanceToRange(LineRange(5, 7)) == 2);
    CHECK(LineRange(5, 7).distanceToRange(LineRange(1, 3)) == 2);
    CHECK(LineRange(2, 4).distanceToRange(LineRange(3, 5)) == 0);
    CHECK(LineRange(2, 4).distanceToLine(1) == 1);
    CHECK(LineRange(2, 4).distanceToLine(3) == 0);
    CHECK(LineRange(2, 4).distanceToLine(6) == 2);
    // 对位 lineRange.ts:241 addMargin
    CHECK(LineRange(2, 5).addMargin(1, 2).equals(LineRange(1, 7)));
    // 对位 lineRange.ts:30 static subtract
    CHECK(LineRange::subtract(LineRange(1, 10), LineRange(3, 5)).size() == 2);
    CHECK(LineRange::subtract(LineRange(1, 3), LineRange(2, 8)).size() == 1);
    CHECK(LineRange::subtract(LineRange(1, 3), LineRange(1, 8)).empty());
    CHECK(LineRange::subtract(LineRange(1, 3), std::nullopt).size() == 1);
    // 对位 lineRange.ts:62 static join（空数组抛错）
    CHECK(LineRange::join({LineRange(1, 3), LineRange(5, 7)}).equals(LineRange(1, 7)));
    CHECK_THROWS_AS(LineRange::join({}), std::invalid_argument);
    // 对位 lineRange.ts:51 static joinMany
    CHECK(LineRange::joinMany({{LineRange(1, 3)}, {LineRange(2, 5)}, {LineRange(8, 9)}}).size() == 2);
    // 对位 lineRange.ts:252 LineRangeSet
    LineRangeSet set;
    set.addRange(LineRange(1, 3));
    set.addRange(LineRange(10, 12));
    set.addRange(LineRange(2, 5));
    CHECK(set.ranges().size() == 2);
    CHECK(set.ranges()[0].equals(LineRange(1, 5)));
    CHECK(set.contains(4));
    CHECK(!set.contains(6));
    CHECK(!set.intersects(LineRange(5, 6)));
    CHECK(set.intersects(LineRange(4, 8)));
    const LineRangeSet u = set.getUnion(LineRangeSet({LineRange(5, 8)}));
    CHECK(u.ranges().size() == 2);
    CHECK(u.ranges()[0].equals(LineRange(1, 8)));
    const LineRangeSet s = set.subtractFrom(LineRange(1, 12));
    CHECK(s.ranges().size() == 1);
    CHECK(s.ranges()[0].equals(LineRange(5, 10)));
    const LineRangeSet i = set.getIntersection(LineRangeSet({LineRange(4, 11)}));
    CHECK(i.ranges().size() == 2);
    CHECK(i.ranges()[0].equals(LineRange(4, 5)));
    CHECK(i.ranges()[1].equals(LineRange(10, 11)));
    CHECK(set.getWithDelta(1).ranges()[0].equals(LineRange(2, 6)));
    CHECK(!set.toString().isEmpty());
}

TEST_CASE("editor core: ranges/columnRange & rangeSingleLine")
{
    // 对位 columnRange.ts:16 fromOffsetRange / :20 构造校验 / :31 toRange /
    // :34 equals / :39 toZeroBasedOffsetRange
    const ColumnRange c = ColumnRange::fromOffsetRange(OffsetRange(1, 4));
    CHECK(c.startColumn == 2);
    CHECK(c.endColumnExclusive == 5);
    CHECK_THROWS_AS(ColumnRange(3, 1), std::invalid_argument);
    CHECK(c.toRange(7).equalsRange(Range(7, 2, 7, 5)));
    CHECK(c.equals(ColumnRange(2, 5)));
    CHECK(c.toZeroBasedOffsetRange().equals(OffsetRange(1, 4)));
    // 对位 rangeSingleLine.ts:15 fromRange / :26 toRange
    const std::optional<RangeSingleLine> single = RangeSingleLine::fromRange(Range(3, 2, 3, 6));
    CHECK(single.has_value());
    CHECK(deref(single).lineNumber == 3);
    CHECK(deref(single).columnRange.equals(ColumnRange(2, 6)));
    CHECK(deref(single).toRange().equalsRange(Range(3, 2, 3, 6)));
    CHECK(!RangeSingleLine::fromRange(Range(1, 1, 2, 2)).has_value());
}

TEST_CASE("editor core: ranges/rangeMapping")
{
    // 对位 rangeMapping.ts:44/51 SingleRangeMapping.reverse
    const SingleRangeMapping m(Range(1, 1, 2, 3), Range(5, 1, 6, 2));
    CHECK(m.reverse().original.equalsRange(Range(5, 1, 6, 2)));
    CHECK(m.reverse().modified.equalsRange(Range(1, 1, 2, 3)));
    // 对位 rangeMapping.ts:18/30/39 RangeMapping.mapPosition/mapRange/reverse
    const RangeMapping mapping(std::vector<SingleRangeMapping>{m});
    // 段前位置：不映射
    CHECK(mapping.mapPosition(Position{0, 1}).position.has_value());
    CHECK(deref(mapping.mapPosition(Position{0, 1}).position).equals(Position{0, 1}));
    // 段内位置：映射为整段区间
    CHECK(mapping.mapPosition(Position{1, 2}).range.has_value());
    CHECK(deref(mapping.mapPosition(Position{1, 2}).range).equalsRange(Range(5, 1, 6, 2)));
    // 段后位置：按文本长度平移（对位 rangeMapping.ts:26-28）
    const PositionOrRange after = mapping.mapPosition(Position{3, 1});
    CHECK(after.position.has_value());
    // betweenPositions(Range(1,1,2,3).end=(2,3), (3,1)) = (1, 0) → (6,2)+(1,0) = (7, 1)
    CHECK(deref(after.position).equals(Position{7, 1}));
    const Range mapped = mapping.mapRange(Range(1, 2, 3, 1));
    CHECK(mapped.equalsRange(Range(5, 1, 7, 1)));
    CHECK(mapping.reverse().mappings.size() == 1);
    CHECK(mapping.reverse().mappings[0].original.equalsRange(Range(5, 1, 6, 2)));
}

TEST_CASE("editor core: misc/eolCounter")
{
    // 对位 eolCounter.ts:15 countEOL：LF / CRLF / 混合（Invalid 复合态）/ 无换行
    CountEolResult r = countEOL(QStringLiteral("a\nb"));
    CHECK(r.eolCount == 1);
    CHECK(r.firstLineLength == 1);
    CHECK(r.lastLineLength == 1);
    CHECK(r.eol == StringEOL::LF);
    r = countEOL(QStringLiteral("ab\r\ncd"));
    CHECK(r.eolCount == 1);
    CHECK(r.firstLineLength == 2);
    CHECK(r.lastLineLength == 2);
    CHECK(r.eol == StringEOL::CRLF);
    r = countEOL(QStringLiteral("a\r\nb\nc\rd"));
    CHECK(r.eolCount == 3);
    CHECK(r.eol == static_cast<StringEOL>(3));
    r = countEOL(QStringLiteral("abc"));
    CHECK(r.eolCount == 0);
    CHECK(r.firstLineLength == 3);
    CHECK(r.lastLineLength == 3);
    CHECK(r.eol == StringEOL::Unknown);
}

TEST_CASE("editor core: misc/rgba")
{
    // 对位 rgba.ts:32 构造收拢 / :39 equals / :48 _clamp / :13 Empty
    RGBA8 c(300, -1, 42, 0);
    CHECK(c.r == 255);
    CHECK(c.g == 0);
    CHECK(c.b == 42);
    CHECK(c.a == 0);
    CHECK(c.equals(RGBA8(255, 0, 42, 0)));
    CHECK(RGBA8::empty().equals(RGBA8(0, 0, 0, 0)));
    CHECK(RGBA8::_clamp(-5) == 0);
    CHECK(RGBA8::_clamp(300) == 255);
    CHECK(RGBA8::_clamp(7) == 7);
}

TEST_CASE("editor core: misc/textModelDefaults")
{
    // 对位 textModelDefaults.ts:6-17 逐键默认值
    CHECK(EDITOR_MODEL_DEFAULTS.tabSize == 4);
    CHECK(EDITOR_MODEL_DEFAULTS.indentSize == 4);
    CHECK(EDITOR_MODEL_DEFAULTS.insertSpaces);
    CHECK(EDITOR_MODEL_DEFAULTS.detectIndentation);
    CHECK(EDITOR_MODEL_DEFAULTS.trimAutoWhitespace);
    CHECK(EDITOR_MODEL_DEFAULTS.largeFileOptimizations);
    CHECK(EDITOR_MODEL_DEFAULTS.bracketPairColorizationOptions.enabled);
    CHECK(!EDITOR_MODEL_DEFAULTS.bracketPairColorizationOptions.independentColorPoolPerBracketType);
}

TEST_CASE("editor core: text/textLength")
{
    // 对位 textLength.ts:27 betweenPositions / :130 addToPosition
    CHECK(TextLength::betweenPositions(Position{3, 5}, Position{3, 9}).equals(TextLength(0, 4)));
    CHECK(TextLength::betweenPositions(Position{3, 5}, Position{5, 2}).equals(TextLength(2, 1)));
    CHECK(TextLength(2, 3).addToPosition(Position{1, 1}).equals(Position{3, 4}));
    CHECK(TextLength(0, 3).addToPosition(Position{1, 1}).equals(Position{1, 4}));
    // 对位 textLength.ts:35 fromPosition / :39 ofRange / :43 ofText / :57 ofSubstr
    CHECK(TextLength::fromPosition(Position{3, 5}).equals(TextLength(2, 4)));
    CHECK(TextLength::ofRange(Range(1, 1, 3, 5)).equals(TextLength(2, 4)));
    CHECK(TextLength::ofText(QStringLiteral("ab\ncd")).equals(TextLength(1, 2)));
    CHECK(TextLength::ofSubstr(QStringLiteral("hello"), OffsetRange(1, 3)).equals(TextLength(0, 2)));
    // 对位 textLength.ts:16 lengthDiffNonNegative / :61 sum
    CHECK(TextLength::lengthDiffNonNegative(TextLength(1, 2), TextLength(2, 5)).equals(TextLength(1, 5)));
    CHECK(TextLength::lengthDiffNonNegative(TextLength(2, 5), TextLength(1, 2)).equals(TextLength::zero()));
    CHECK(TextLength::sum<int>({1, 2, 3}, [](int) { return TextLength(0, 1); }).equals(TextLength(0, 3)));
    // 对位 textLength.ts:74/81/88/95/99 比较
    const TextLength a(1, 2);
    CHECK(TextLength(0, 9).isLessThan(a));
    CHECK(a.isGreaterThan(TextLength(0, 9)));
    CHECK(a.isGreaterThanOrEqualTo(a));
    CHECK(a.equals(TextLength(1, 2)));
    CHECK(a.compare(TextLength(1, 3)) < 0);
    CHECK(a.compare(TextLength(2, 0)) < 0);
    CHECK(a.compare(a) == 0);
    // 对位 textLength.ts:106 add / :114 createRange / :122 toRange / :126 toLineRange
    CHECK(TextLength(1, 2).add(TextLength(3, 4)).equals(TextLength(4, 4)));
    CHECK(TextLength(0, 2).add(TextLength(3, 4)).equals(TextLength(3, 4)));
    CHECK(TextLength(0, 3).createRange(Position{2, 1}).equalsRange(Range(2, 1, 2, 4)));
    CHECK(TextLength(2, 3).createRange(Position{2, 1}).equalsRange(Range(2, 1, 4, 4)));
    CHECK(TextLength(2, 3).toRange().equalsRange(Range(1, 1, 3, 4)));
    CHECK(TextLength(2, 3).toLineRange().equals(LineRange(1, 4)));
    // 对位 textLength.ts:138 addToRange
    CHECK(TextLength(1, 0).addToRange(Range(1, 1, 2, 2)).equalsRange(Range(2, 1, 3, 1)));
    CHECK(TextLength(1, 2).toString() == QStringLiteral("1,2"));
}

TEST_CASE("editor core: stringBuilder")
{
    // 对位 stringBuilder.ts:64 constructor / :131 appendString / :77 build
    StringBuilder sb(16);
    sb.appendString(QStringLiteral("hello"));
    sb.appendString(QStringLiteral(" world"));
    CHECK(sb.build() == QStringLiteral("hello world"));
    // 对位 stringBuilder.ts:108 appendCharCode（代理对不满不 flush 的边界同语义）
    StringBuilder sb2(4);
    sb2.appendCharCode(0x61);
    sb2.appendASCIICharCode(0x62);
    sb2.appendCharCode(0xD83D);
    sb2.appendCharCode(0xDE00);
    CHECK(sb2.build() == QStringLiteral("ab\U0001F600"));
    // 对位 stringBuilder.ts:72 reset
    sb.reset();
    CHECK(sb.build().isEmpty());
    // 对位 stringBuilder.ts:34 decodeUTF16LE：BOM 保留
    const char16_t bom[] = {0xFEFF, u'a', u'b'};
    CHECK(StringBuilder::decodeUTF16LE(bom, 0, 3) == QString::fromStdU16String(u"\uFEFFab"));
    const char16_t plain[] = {u'a', u'b'};
    CHECK(StringBuilder::decodeUTF16LE(plain, 0, 2) == QStringLiteral("ab"));
    CHECK(StringBuilder::decodeUTF16LE(plain, 1, 1) == QStringLiteral("b"));
}
