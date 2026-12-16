// 对位验收：base/common/arrays.ts 与 base/common/sequence.ts 的成员面。
// 覆盖值域无关的通用变换（tail / equals / 二分 / quickselect / 分组 / 差集 / top /
// coalesce / 去重 / 定位与插入 / 洗牌 / 比较器族 / ArrayQueue / CallbackIterable /
// Permutation / sum）以及 Sequence 的 splice 事件。
#include "base/common/arrays.h"
#include "base/common/sequence.h"

#include <QString>

#include <doctest/doctest.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

using namespace nextpilot::plotscope::foundation;

TEST_SUITE("arrays")
{
    TEST_CASE("tail：末元素与其余元素")
    {
        const std::vector<int> data{1, 2, 3};
        const auto [rest, last] = tail(data);
        CHECK(rest == std::vector<int>{1, 2});
        CHECK(last == 3);
        CHECK_THROWS_AS(tail(std::vector<int>{}), Error);
    }

    TEST_CASE("equals：同一、未给、长度不等、逐项不等")
    {
        const std::vector<int> a{1, 2, 3};
        const std::vector<int> b{1, 2, 3};
        const std::vector<int> c{1, 2, 4};
        const std::vector<int> d{1, 2};

        CHECK(equals(&a, &a));
        CHECK(equals(&a, &b));
        CHECK_FALSE(equals(&a, static_cast<const std::vector<int> *>(nullptr)));
        CHECK(equals<int>(static_cast<const std::vector<int> *>(nullptr), nullptr));
        CHECK_FALSE(equals(&a, &c));
        CHECK_FALSE(equals(&a, &d));
    }

    TEST_CASE("binarySearch / binarySearch2：命中与插入点")
    {
        const std::vector<int> sorted{1, 3, 5, 7, 9};
        CHECK(binarySearch(sorted, 5, numberComparator) == 2);
        CHECK(binarySearch(sorted, 1, numberComparator) == 0);
        // 未命中：返回 -(插入点 + 1)
        CHECK(binarySearch(sorted, 4, numberComparator) == -3);
        CHECK(binarySearch(sorted, 10, numberComparator) == -6);
        CHECK(binarySearch2(0, [](int) { return 1; }) == -1);
    }

    TEST_CASE("quickSelect：第 nth 小元素")
    {
        const std::vector<int> data{7, 1, 5, 3, 9};
        CHECK(quickSelect(0, data, numberComparator) == 1);
        CHECK(quickSelect(2, data, numberComparator) == 5);
        CHECK(quickSelect(4, data, numberComparator) == 9);
        CHECK_THROWS_AS(quickSelect(5, data, numberComparator), Error);
        CHECK_THROWS_AS(quickSelect(-1, data, numberComparator), Error);
    }

    TEST_CASE("groupBy / groupAdjacentBy：分组保序")
    {
        const std::vector<int> data{3, 1, 2, 2, 3};
        const auto groups = groupBy(data, numberComparator);
        REQUIRE(groups.size() == 3);
        CHECK(groups[0] == std::vector<int>{1});
        CHECK(groups[1] == std::vector<int>{2, 2});
        CHECK(groups[2] == std::vector<int>{3, 3});

        const auto adjacent = groupAdjacentBy(std::vector<int>{1, 1, 2, 3, 3, 3}, [](int a, int b) { return a == b; });
        REQUIRE(adjacent.size() == 3);
        CHECK(adjacent[0].size() == 2);
        CHECK(adjacent[1].size() == 1);
        CHECK(adjacent[2].size() == 3);
    }

    TEST_CASE("forEachAdjacent / forEachWithNeighbors：两端缺邻居")
    {
        const std::vector<int> arr{1, 2, 3};
        std::vector<std::pair<int, int>> pairs;
        forEachAdjacent(arr, [&pairs](const int *a, const int *b) { pairs.emplace_back(a ? *a : 0, b ? *b : 0); });
        REQUIRE(pairs.size() == 4);
        CHECK(pairs.front() == std::make_pair(0, 1));
        CHECK(pairs.back() == std::make_pair(3, 0));

        int visited = 0;
        forEachWithNeighbors(arr, [&visited](const int *before, int element, const int *after) {
            visited++;
            if (element == 1)
            {
                CHECK(before == nullptr);
                CHECK(after != nullptr);
            }
        });
        CHECK(visited == 3);
    }

    TEST_CASE("concatArrays / arrayInsert / insertInto / splice")
    {
        const auto joined = concatArrays<int>({{1, 2}, {3}, {}});
        CHECK(joined == std::vector<int>{1, 2, 3});

        CHECK(arrayInsert(std::vector<int>{1, 4}, 1, {2, 3}) == std::vector<int>{1, 2, 3, 4});

        std::vector<int> target{1, 4};
        insertInto(target, 1, {2, 3});
        CHECK(target == std::vector<int>{1, 2, 3, 4});

        std::vector<int> spliced{1, 2, 3, 4};
        const auto removed = splice(spliced, 1, 2, {9});
        CHECK(removed == std::vector<int>{2, 3});
        CHECK(spliced == std::vector<int>{1, 9, 4});
    }

    TEST_CASE("sortedDiff / delta：有序数组差集")
    {
        const std::vector<int> before{1, 2, 3};
        const std::vector<int> after{1, 3, 4};
        const auto splices = sortedDiff(before, after, numberComparator);
        REQUIRE_FALSE(splices.empty());
        CHECK(splices.front().start == 1);

        const auto diff = delta(before, after, numberComparator);
        CHECK(diff.removed == std::vector<int>{2});
        CHECK(diff.added == std::vector<int>{4});
    }

    TEST_CASE("top：取前 n 个，且不改原数组")
    {
        const std::vector<int> data{5, 1, 4, 2, 3};
        CHECK(top(data, numberComparator, 3) == std::vector<int>{1, 2, 3});
        CHECK(top(data, numberComparator, 0).empty());
        CHECK(data == std::vector<int>{5, 1, 4, 2, 3});

        auto future = topAsync(std::vector<int>{5, 1, 4, 2, 3}, numberComparator, 2, 2);
        CHECK(future.get() == std::vector<int>{1, 2});
    }

    TEST_CASE("coalesce / coalesceInPlace：去假值")
    {
        const std::vector<std::optional<int>> data{1, std::nullopt, 2, std::nullopt};
        CHECK(coalesce(data) == std::vector<int>{1, 2});

        std::vector<std::optional<int>> inPlace{std::nullopt, 3, std::nullopt, 4};
        coalesceInPlace(inPlace);
        REQUIRE(inPlace.size() == 2);
        CHECK(*inPlace[0] == 3);
        CHECK(*inPlace[1] == 4);
    }

    TEST_CASE("move / removeFastWithoutKeepingOrder / pushToStart / pushToEnd / pushMany")
    {
        std::vector<int> moved{1, 2, 3, 4};
        move(moved, 0, 2);
        CHECK(moved == std::vector<int>{2, 3, 1, 4});

        std::vector<int> fast{1, 2, 3, 4};
        removeFastWithoutKeepingOrder(fast, 1);
        CHECK(fast == std::vector<int>{1, 4, 3});

        std::vector<int> pushed{1, 2, 3};
        pushToStart(pushed, 3);
        CHECK(pushed == std::vector<int>{3, 1, 2});
        pushToEnd(pushed, 3);
        CHECK(pushed == std::vector<int>{1, 2, 3});
        pushMany(pushed, {4, 5});
        CHECK(pushed == std::vector<int>{1, 2, 3, 4, 5});
    }

    TEST_CASE("isFalsyOrEmpty / isNonEmptyArray / asArray / getRandomElement")
    {
        const std::vector<int> empty;
        const std::vector<int> one{1};
        CHECK(isFalsyOrEmpty<int>(nullptr));
        CHECK(isFalsyOrEmpty(&empty));
        CHECK_FALSE(isFalsyOrEmpty(&one));
        CHECK_FALSE(isNonEmptyArray<int>(nullptr));
        CHECK(isNonEmptyArray(&one));

        CHECK(asArray(7) == std::vector<int>{7});
        CHECK(asArray(one) == std::vector<int>{1});
        CHECK_FALSE(getRandomElement(empty).has_value());
        CHECK(getRandomElement(one).value() == 1);
    }

    TEST_CASE("distinct / withoutDuplicates / uniqueFilter / commonPrefixLength")
    {
        const std::vector<QString> data{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("a")};
        CHECK(distinct(data).size() == 2);
        CHECK(distinct(data, [](const QString &s) { return s.toUpper(); }).size() == 2);

        const std::vector<int> dup{3, 1, 3, 2};
        CHECK(withoutDuplicates(dup) == std::vector<int>{1, 2, 3});

        auto filter = uniqueFilter<int, int>([](int v) { return v; });
        CHECK(filter(1));
        CHECK_FALSE(filter(1));
        CHECK(filter(2));

        CHECK(commonPrefixLength(std::vector<int>{1, 2, 3}, std::vector<int>{1, 2, 4}) == 2);
        CHECK(commonPrefixLength(std::vector<int>{1}, std::vector<int>{1, 2}) == 1);
    }

    TEST_CASE("range / index / insert / remove")
    {
        CHECK(range(3) == std::vector<int>{0, 1, 2});
        CHECK(range(2, 5) == std::vector<int>{2, 3, 4});
        CHECK(range(3, 1) == std::vector<int>{3, 2});

        const std::vector<QString> items{QStringLiteral("x"), QStringLiteral("y")};
        const auto byKey = index(items, [](const QString &s) { return s; });
        CHECK(byKey.size() == 2);
        CHECK(byKey.at(QStringLiteral("y")) == QStringLiteral("y"));

        std::vector<int> array{1, 2};
        const auto undo = insert(array, 3);
        CHECK(array == std::vector<int>{1, 2, 3});
        undo();
        CHECK(array == std::vector<int>{1, 2});

        const auto removed = remove(array, 2);
        REQUIRE(removed.has_value());
        CHECK(*removed == 2);
        CHECK_FALSE(remove(array, 9).has_value());
    }

    TEST_CASE("shuffle：同种子可复现，且元素不变")
    {
        std::vector<int> a{1, 2, 3, 4, 5};
        std::vector<int> b{1, 2, 3, 4, 5};
        shuffle(a, 42.0);
        shuffle(b, 42.0);
        CHECK(a == b);

        std::vector<int> sorted = a;
        std::sort(sorted.begin(), sorted.end());
        CHECK(sorted == std::vector<int>{1, 2, 3, 4, 5});
    }

    TEST_CASE("mapArrayOrNot / mapFilter / sum / sumBy")
    {
        CHECK(mapArrayOrNot(std::vector<int>{1, 2}, [](int v) { return v * 2; }) == std::vector<int>{2, 4});
        CHECK(mapArrayOrNot(3, [](int v) { return v * 2; }) == 6);

        const auto mapped = mapFilter<int, int>(std::vector<int>{1, 2, 3, 4}, [](int v) -> std::optional<int> {
            return v % 2 == 0 ? std::optional<int>(v) : std::nullopt;
        });
        CHECK(mapped == std::vector<int>{2, 4});

        CHECK(sum({1, 2, 3}) == 6);
        CHECK(sumBy(std::vector<QString>{QStringLiteral("ab"), QStringLiteral("c")},
                    [](const QString &s) { return static_cast<int>(s.size()); }) == 3);
    }

    TEST_CASE("比较器族：compareBy / tieBreakComparators / booleanComparator / reverseOrder / compareUndefinedSmallest")
    {
        struct Item
        {
            int primary;
            int secondary;
        };
        std::vector<Item> items{{2, 1}, {1, 2}, {1, 1}};
        std::sort(items.begin(), items.end(),
                  compareBy<Item, int>([](const Item &i) { return i.primary; }, numberComparator));
        CHECK(items.front().primary == 1);
        CHECK(items.back().primary == 2);

        const auto tie = tieBreakComparators<Item>(
            compareBy<Item, int>([](const Item &i) { return i.primary; }, numberComparator),
            compareBy<Item, int>([](const Item &i) { return i.secondary; }, numberComparator));
        CHECK(tie(Item{1, 1}, Item{1, 2}) < 0);

        CHECK(booleanComparator(false, true) < 0);
        CHECK(booleanComparator(true, true) == 0);

        const Comparator<int> asc = numberComparator;
        CHECK(reverseOrder(asc)(1, 2) > 0);

        const auto undefinedSmallest = compareUndefinedSmallest(asc);
        CHECK(undefinedSmallest(std::nullopt, 1) < 0);
        CHECK(undefinedSmallest(std::nullopt, std::nullopt) == 0);
        CHECK(undefinedSmallest(2, 1) > 0);

        CHECK(CompareResult::isLessThan(-1));
        CHECK(CompareResult::isNeitherLessOrGreaterThan(0));
        CHECK(CompareResult::isGreaterThan(1));
    }

    TEST_CASE("ArrayQueue：消费两端与计数")
    {
        const std::vector<int> items{1, 2, 3, 4, 5};
        ArrayQueue<int> queue(items);
        CHECK(queue.length() == 5);
        CHECK(queue.peek().value() == 1);
        CHECK(queue.peekLast().value() == 5);

        const auto taken = queue.takeWhile([](int v) { return v < 3; });
        REQUIRE(taken.has_value());
        CHECK(*taken == std::vector<int>{1, 2});
        CHECK(queue.length() == 3);

        const auto fromEnd = queue.takeFromEndWhile([](int v) { return v > 4; });
        REQUIRE(fromEnd.has_value());
        CHECK(*fromEnd == std::vector<int>{5});
        CHECK(queue.length() == 2);

        CHECK(queue.dequeue().value() == 3);
        CHECK(queue.removeLast().value() == 4);
        CHECK(queue.length() == 0);
        CHECK_FALSE(queue.dequeue().has_value());
        CHECK(queue.takeCount(2).empty());
    }

    TEST_CASE("CallbackIterable：forEach / toArray / filter / map / some / findFirst / findLast / findLastMaxBy")
    {
        const std::vector<int> items{1, 2, 3, 4};
        const CallbackIterable<int> iterable([&items](const std::function<bool(const int &)> &cb) {
            for (const auto &item : items)
            {
                if (!cb(item))
                {
                    return;
                }
            }
        });

        int sumAll = 0;
        iterable.forEach([&sumAll](int v) { sumAll += v; });
        CHECK(sumAll == 10);
        CHECK(iterable.toArray() == items);
        CHECK(iterable.filter([](int v) { return v % 2 == 0; }).toArray() == std::vector<int>{2, 4});
        CHECK(iterable.map<QString>([](int v) { return QString::number(v); }).toArray().size() == 4);

        CHECK(iterable.some([](int v) { return v == 3; }));
        CHECK_FALSE(iterable.some([](int v) { return v == 9; }));
        CHECK(iterable.findFirst([](int v) { return v > 1; }).value() == 2);
        CHECK(iterable.findLast([](int v) { return v < 4; }).value() == 3);
        CHECK(iterable.findLastMaxBy([](const int &a, const int &b) { return a - b; }).value() == 4);
        CHECK(CallbackIterable<int>::empty().toArray().empty());
    }

    TEST_CASE("Permutation：排序重排与逆重排")
    {
        const std::vector<int> data{3, 1, 2};
        const auto permutation = Permutation::createSortPermutation(data, numberComparator);
        CHECK(permutation.apply(data) == std::vector<int>{1, 2, 3});

        const auto inverse = permutation.inverse();
        const auto sorted = permutation.apply(data);
        CHECK(inverse.apply(sorted) == data);
    }

    TEST_CASE("Sequence：splice 改元素并广播描述")
    {
        Sequence<int> sequence;
        std::vector<ISplice<int>> events;
        sequence.onDidSplice()([&events](const ISplice<int> &splice) { events.push_back(splice); });

        sequence.splice(0, 0, {1, 2, 3});
        CHECK(sequence.elements() == std::vector<int>{1, 2, 3});
        sequence.splice(1, 1, {9});
        CHECK(sequence.elements() == std::vector<int>{1, 9, 3});
        REQUIRE(events.size() == 2);
        CHECK(events.back().start == 1);
        CHECK(events.back().deleteCount == 1);
        CHECK(events.back().toInsert == std::vector<int>{9});
    }
}
