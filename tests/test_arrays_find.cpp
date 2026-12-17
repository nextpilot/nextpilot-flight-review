/*
 * arraysFind.ts 对位验收（VSCode 1.148.0 src/vs/base/common/arraysFind.ts）
 *   - findFirst / findLast 与 findFirstIdx / findLastIdx：fromIndex 语义、无命中回 undefined / -1
 *   - 单调二分族：findFirstMonotonous / findLastMonotonous / findFirstIdxMonotonous /
 *     findFirstIdxMonotonousOrArrLen（全假时回 endIdxEx）
 *   - MonotonousArray：游标复用 + assertInvariants 下谓词变弱的不变量校验
 *   - findFirstMax / findLastMax / findFirstMin / findMaxIdx / mapFindFirst
 */
#include "base/common/arraysFind.h"

#include "doctest_compat.h"

#include <QString>

#include <stdexcept>
#include <string>
#include <vector>

using nextpilot::plotscope::foundation::findFirst;
using nextpilot::plotscope::foundation::findFirstIdx;
using nextpilot::plotscope::foundation::findFirstIdxMonotonous;
using nextpilot::plotscope::foundation::findFirstIdxMonotonousOrArrLen;
using nextpilot::plotscope::foundation::findFirstMax;
using nextpilot::plotscope::foundation::findFirstMin;
using nextpilot::plotscope::foundation::findFirstMonotonous;
using nextpilot::plotscope::foundation::findLast;
using nextpilot::plotscope::foundation::findLastIdx;
using nextpilot::plotscope::foundation::findLastIdxMonotonous;
using nextpilot::plotscope::foundation::findLastMax;
using nextpilot::plotscope::foundation::findLastMonotonous;
using nextpilot::plotscope::foundation::findMaxIdx;
using nextpilot::plotscope::foundation::mapFindFirst;
using nextpilot::plotscope::foundation::MonotonousArray;

TEST_CASE("arraysFind 线性查找")
{
    const std::vector<int> v{10, 20, 30, 20, 10};

    SUBCASE("findLast / findLastIdx 从末尾向前")
    {
        OK(findLastIdx(v, [](int x, int) { return x == 20; }) == 3, "findLastIdx 命中最后那个 20");
        OK(findLastIdx(v, [](int x, int) { return x == 20; }, 2) == 1, "fromIndex=2 时向前找首个命中");
        OK(findLastIdx(v, [](int x, int) { return x == 99; }) == -1, "无命中返回 -1");
        const auto hit = findLast(v, [](int x, int) { return x == 10; });
        OK(hit.has_value() && *hit == 10, "findLast 返回最后那个 10");
        OK(!findLast(v, [](int x, int) { return x == 99; }).has_value(), "findLast 无命中回 undefined");
    }

    SUBCASE("findFirst / findFirstIdx 从前往后")
    {
        OK(findFirstIdx(v, [](int x, int) { return x == 20; }) == 1, "findFirstIdx 命中首个 20");
        OK(findFirstIdx(v, [](int x, int) { return x == 20; }, 2) == 3, "fromIndex=2 时跳过首个命中");
        const auto hit = findFirst(v, [](int x, int) { return x == 10; });
        OK(hit.has_value() && *hit == 10, "findFirst 返回首个 10");
        OK(findFirstIdx(v, [](int x, int) { return x == 99; }) == -1, "无命中返回 -1");
    }

    SUBCASE("泛型承载：QString 元素")
    {
        const std::vector<QString> names{QStringLiteral("alpha"), QStringLiteral("beta")};
        const auto hit = findFirst(names, [](const QString &s, int) { return s.startsWith(QLatin1Char('b')); });
        OK(hit.has_value() && *hit == QStringLiteral("beta"), "findFirst 在 QString 数组上命中");
        OK(!findLast(names, [](const QString &s, int) { return s.startsWith(QLatin1Char('z')); }).has_value(),
           "QString 无命中回 undefined");
    }
}

TEST_CASE("arraysFind 单调二分")
{
    // 谓词单调：[true, true, false, false]
    const std::vector<int> v{1, 2, 3, 4};

    SUBCASE("findLastMonotonous / findLastIdxMonotonous")
    {
        OK(findLastIdxMonotonous(v, [](int x) { return x <= 2; }) == 1, "最后一个 <= 2 的下标是 1");
        OK(findLastIdxMonotonous(v, [](int x) { return x > 100; }) == -1, "全假返回 startIdx - 1 = -1");
        const auto hit = findLastMonotonous(v, [](int x) { return x <= 3; });
        OK(hit.has_value() && *hit == 3, "findLastMonotonous 返回 3");
        OK(!findLastMonotonous(v, [](int x) { return x > 100; }).has_value(), "全假回 undefined");
    }

    SUBCASE("findFirstMonotonous / findFirstIdxMonotonous")
    {
        OK(findFirstIdxMonotonous(v, [](int x) { return x >= 3; }) == 2, "第一个 >= 3 的下标是 2");
        OK(findFirstIdxMonotonous(v, [](int x) { return x > 100; }) == -1, "全假返回 -1");
        OK(findFirstIdxMonotonousOrArrLen(v, [](int x) { return x > 100; }) == static_cast<int>(v.size()),
           "全假返回 endIdxEx（array.length）");
        const auto hit = findFirstMonotonous(v, [](int x) { return x >= 2; });
        OK(hit.has_value() && *hit == 2, "findFirstMonotonous 返回 2");
        OK(!findFirstMonotonous(v, [](int x) { return x > 100; }).has_value(), "全假回 undefined");
    }
}

TEST_CASE("arraysFind MonotonousArray")
{
    const std::vector<int> v{1, 2, 3, 4, 5};
    MonotonousArray<int> ma(v);

    OK(ma.findLastMonotonous([](int x) { return x <= 2; }).value() == 2, "首次查询 <= 2 得 2");
    OK(ma.findLastMonotonous([](int x) { return x <= 4; }).value() == 4, "更弱谓词继续在游标之后命中 4");

    MonotonousArray<int>::assertInvariants = true;
    MonotonousArray<int> strict(v);
    strict.findLastMonotonous([](int x) { return x <= 4; });
    bool threw = false;
    try
    {
        // 更强谓词（更多 false）违反"后续谓词必须更弱"的不变量
        strict.findLastMonotonous([](int x) { return x <= 1; });
    }
    catch (const std::runtime_error &)
    {
        threw = true;
    }
    OK(threw, "assertInvariants 打开时更强谓词抛错");
    MonotonousArray<int>::assertInvariants = false;
}

TEST_CASE("arraysFind 极值与映射")
{
    // 两个并列最长者（dddd/eeee）承载基准 findFirstMax（>0 严格更新→首个）与
    // findLastMax（>=0 更新→最后一个）的语义差异。
    const std::vector<std::string> words{"bb", "ccc", "dddd", "a", "eeee"};
    auto byLength = [](const std::string &a, const std::string &b) {
        return static_cast<int>(a.size()) - static_cast<int>(b.size());
    };

    // 空数组：三项极值查找都回 undefined / -1
    const std::vector<std::string> empty;
    OK(!findFirstMax(empty, byLength).has_value(), "空数组无最大值");
    OK(findMaxIdx(empty, byLength) == -1, "空数组 findMaxIdx 返回 -1");

    OK(findFirstMax(words, byLength).value_or("") == "dddd", "findFirstMax 返回首个最长者 dddd");
    OK(findLastMax(words, byLength).value_or("") == "eeee", "findLastMax 返回最后一个最长者 eeee");
    OK(*findFirstMin(words, byLength) == "a", "findFirstMin 返回首个最短者 a");
    OK(findMaxIdx(words, byLength) == 2, "findMaxIdx 指向首个 dddd");

    SUBCASE("mapFindFirst")
    {
        const std::vector<int> nums{1, 3, 4, 6};
        const auto firstEven = mapFindFirst<std::string>(nums, [](int x) -> std::optional<std::string> {
            if (x % 2 != 0)
                return std::nullopt;
            return std::to_string(x);
        });
        OK(firstEven.has_value() && *firstEven == "4", "mapFindFirst 返回首个非 undefined 的映射结果");
        OK(!mapFindFirst<std::string>(nums, [](int) -> std::optional<std::string> { return std::nullopt; }).has_value(),
           "全部映射为 undefined 时回 undefined");
    }
}
