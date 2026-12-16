// 对位验收：base/common 下 idGenerator / functional / hierarchicalKind /
// stopwatch / range / lazy / numbers / marshallingIds / ime / navigator /
// search / linkedText / controlFlow / uuid / jsonc / envfile / parsers /
// equals / iterator 的成员面。
// 覆盖自增 id、只调用一次包装、层级 kind 的四则关系、计时启停、
// 区间交并补、惰性求值三态与异常重抛、数值工具与滑动窗口、
// 相等比较器族与结构化 key、序列迭代工具。
#include "base/common/controlFlow.h"
#include "base/common/envfile.h"
#include "base/common/equals.h"
#include "base/common/functional.h"
#include "base/common/hierarchicalKind.h"
#include "base/common/idGenerator.h"
#include "base/common/ime.h"
#include "base/common/iterator.h"
#include "base/common/jsonc.h"
#include "base/common/keyCodes.h"
#include "base/common/keybindingParser.h"
#include "base/common/keybindings.h"
#include "base/common/lazy.h"
#include "base/common/linkedText.h"
#include "base/common/marshallingIds.h"
#include "base/common/navigator.h"
#include "base/common/numbers.h"
#include "base/common/objects.h"
#include "base/common/parsers.h"
#include "base/common/range.h"
#include "base/common/search.h"
#include "base/common/stopwatch.h"
#include "base/common/media.h"
#include "base/common/ports.h"
#include "base/common/uuid.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <doctest/doctest.h>

#include <optional>
#include <stdexcept>
#include <thread>

#include <vector>

using namespace nextpilot::plotscope::base;
using nextpilot::plotscope::foundation::BugIndicatingError;

TEST_SUITE("common_utils")
{
    TEST_CASE("IdGenerator：前缀 + 自增序号")
    {
        IdGenerator gen(QStringLiteral("id#"));
        CHECK(gen.nextId() == QStringLiteral("id#1"));
        CHECK(gen.nextId() == QStringLiteral("id#2"));

        IdGenerator other(QStringLiteral("x-"));
        CHECK(other.nextId() == QStringLiteral("x-1"));
    }

    TEST_CASE("createSingleCallFunction：只执行一次，后调直接返回")
    {
        int calls = 0;
        int didRun = 0;
        auto single = createSingleCallFunction([&calls] { ++calls; }, [&didRun] { ++didRun; });

        single();
        single();
        single();

        CHECK(calls == 1);
        CHECK(didRun == 1);
    }

    TEST_CASE("createSingleCallFunction：首调抛异常时仍执行回调并继续抛出")
    {
        int didRun = 0;
        auto single = createSingleCallFunction([] { throw std::runtime_error("boom"); }, [&didRun] { ++didRun; });

        CHECK_THROWS_AS(single(), std::runtime_error);
        CHECK(didRun == 1);
    }

    TEST_CASE("HierarchicalKind：equals / contains / intersects / append")
    {
        const HierarchicalKind git(QStringLiteral("git"));
        const HierarchicalKind gitStash(QStringLiteral("git.stash"));
        const HierarchicalKind other(QStringLiteral("svn"));

        CHECK(git.equals(HierarchicalKind(QStringLiteral("git"))));
        CHECK(git.contains(gitStash));
        CHECK_FALSE(gitStash.contains(git));
        CHECK(git.intersects(gitStash));
        CHECK_FALSE(git.intersects(other));
        CHECK(HierarchicalKind::Empty.contains(other));

        CHECK(git.append(QStringList{QStringLiteral("add")}).value == QStringLiteral("git.add"));
        CHECK(HierarchicalKind::Empty.append(QStringList{QStringLiteral("a"), QStringLiteral("b")}).value ==
              QStringLiteral("a.b"));
    }

    TEST_CASE("StopWatch：elapsed 单调递增，stop 后冻结")
    {
        auto watch = StopWatch::create();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const double running = watch.elapsed();
        CHECK(running >= 1.0);

        watch.stop();
        const double frozen = watch.elapsed();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        CHECK(watch.elapsed() == frozen);

        watch.reset();
        CHECK(watch.elapsed() >= 0.0);
    }

    TEST_CASE("Range：intersect / isEmpty / intersects / relativeComplement")
    {
        const IRange one{0, 10};

        CHECK(Range::intersect(one, IRange{5, 15}).start == 5);
        CHECK(Range::intersect(one, IRange{5, 15}).end == 10);
        CHECK(Range::isEmpty(Range::intersect(one, IRange{10, 20})));
        CHECK(Range::intersects(one, IRange{9, 20}));
        CHECK_FALSE(Range::intersects(one, IRange{20, 30}));

        const auto complement = Range::relativeComplement(IRange{0, 10}, IRange{3, 6});
        REQUIRE(complement.size() == 2);
        CHECK(complement[0].start == 0);
        CHECK(complement[0].end == 3);
        CHECK(complement[1].start == 6);
        CHECK(complement[1].end == 10);

        CHECK(Range::relativeComplement(IRange{0, 10}, IRange{0, 10}).empty());
    }

    TEST_CASE("Lazy：求值一次、rawValue 前后、异常重抛")
    {
        int runs = 0;
        Lazy<int> lazy([&runs] {
            ++runs;
            return 42;
        });

        CHECK_FALSE(lazy.hasValue());
        CHECK_FALSE(lazy.rawValue().has_value());
        CHECK(lazy.value() == 42);
        CHECK(lazy.value() == 42);
        CHECK(runs == 1);
        CHECK(lazy.hasValue());
        CHECK(lazy.rawValue().value() == 42);

        Lazy<int> failing([]() -> int { throw std::runtime_error("boom"); });
        CHECK_THROWS_AS(failing.value(), std::runtime_error);
        CHECK_THROWS_AS(failing.value(), std::runtime_error);
    }

    TEST_CASE("numbers：clamp / rot / Counter / 均值")
    {
        CHECK(clamp(5, 0, 3) == 3);
        CHECK(clamp(-1, 0, 3) == 0);
        CHECK(rot(-1, 5) == 4);
        CHECK(rot(7, 5) == 2);

        Counter counter;
        CHECK(counter.getNext() == 0);
        CHECK(counter.getNext() == 1);

        MovingAverage moving;
        CHECK(moving.update(10) == 10);
        CHECK(moving.update(20) == 15);

        SlidingWindowAverage sliding(2);
        CHECK(sliding.update(10) == 10);
        CHECK(sliding.update(20) == 15);
        CHECK(sliding.update(30) == 25);
    }

    TEST_CASE("numbers：formatTokenCount 四档")
    {
        CHECK(formatTokenCount(999) == QStringLiteral("999"));
        CHECK(formatTokenCount(1500) == QStringLiteral("2K"));
        CHECK(formatTokenCount(950'000) == QStringLiteral("1M"));
        CHECK(formatTokenCount(1'500'000) == QStringLiteral("1.5M"));
        CHECK(formatTokenCount(2'000'000) == QStringLiteral("2M"));
    }

    TEST_CASE("numbers：isPointWithinTriangle")
    {
        CHECK(isPointWithinTriangle(1, 1, 0, 0, 4, 0, 0, 4));
        CHECK_FALSE(isPointWithinTriangle(3, 3, 0, 0, 4, 0, 0, 4));
    }

    TEST_CASE("numbers：randomChance 边界值")
    {
        CHECK_FALSE(randomChance(0));
        CHECK(randomChance(1));
    }

    TEST_CASE("ArrayNavigator：起点前为 null，next/previous/last 游走")
    {
        ArrayNavigator<QString> nav({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")});

        CHECK_FALSE(nav.current().has_value());
        CHECK(nav.next().value() == QStringLiteral("a"));
        CHECK(nav.next().value() == QStringLiteral("b"));
        CHECK(nav.last().value() == QStringLiteral("c"));
        CHECK_FALSE(nav.next().has_value());
        CHECK(nav.first().value() == QStringLiteral("a"));
        CHECK(nav.previous().value() == QStringLiteral("a"));
        CHECK_FALSE(nav.previous().has_value());
    }

    TEST_CASE("ArrayNavigator：显式 start/end 窗口")
    {
        ArrayNavigator<QString> nav({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")}, 1, 2);

        CHECK(nav.first().value() == QStringLiteral("b"));
        CHECK(nav.next().value() == QStringLiteral("b"));
        CHECK(nav.next().value() == QStringLiteral("c"));
        CHECK(nav.next().has_value());
        CHECK(nav.last().value() == QStringLiteral("c"));
    }

    TEST_CASE("buildReplaceStringWithCasePreserved：大小写与连接符")
    {
        CHECK(buildReplaceStringWithCasePreserved(QStringList{QStringLiteral("FOO")}, QStringLiteral("bar")) ==
              QStringLiteral("BAR"));
        CHECK(buildReplaceStringWithCasePreserved(QStringList{QStringLiteral("foo")}, QStringLiteral("BAR")) ==
              QStringLiteral("bar"));
        CHECK(buildReplaceStringWithCasePreserved(QStringList{QStringLiteral("Foo")}, QStringLiteral("bar")) ==
              QStringLiteral("Bar"));
        CHECK(buildReplaceStringWithCasePreserved(QStringList{QStringLiteral("foo-bar")}, QStringLiteral("x-y")) ==
              QStringLiteral("x-y"));
        CHECK(buildReplaceStringWithCasePreserved(std::nullopt, QStringLiteral("bar")) == QStringLiteral("bar"));
    }

    TEST_CASE("parseLinkedText：文本、链接、标题")
    {
        const LinkedText parsed = parseLinkedText(QStringLiteral("见 [文档](https://a.b \"标题\") 结尾"));
        REQUIRE(parsed.nodes.size() == 3);
        CHECK(std::get<QString>(parsed.nodes[0]) == QStringLiteral("见 "));

        const ILink &link = std::get<ILink>(parsed.nodes[1]);
        CHECK(link.label == QStringLiteral("文档"));
        CHECK(link.href == QStringLiteral("https://a.b"));
        CHECK(link.title.value() == QStringLiteral("标题"));

        CHECK(std::get<QString>(parsed.nodes[2]) == QStringLiteral(" 结尾"));
        CHECK(parsed.toString() == QStringLiteral("见 文档 结尾"));

        const LinkedText plain = parseLinkedText(QStringLiteral("command:foo"));
        REQUIRE(plain.nodes.size() == 1);
        CHECK(std::get<QString>(plain.nodes[0]) == QStringLiteral("command:foo"));
    }

    TEST_CASE("IME：enable/disable 广播变更")
    {
        IMEImpl ime;
        int changes = 0;
        auto subscription = ime.onDidChange()([&changes]() { ++changes; });

        CHECK(ime.enabled());
        ime.disable();
        CHECK_FALSE(ime.enabled());
        ime.enable();
        CHECK(ime.enabled());
        CHECK(changes == 2);
    }

    TEST_CASE("parseEnvFile：export 前缀、引号、注释与转义")
    {
        const std::map<QString, QString> env = parseEnvFile(QStringLiteral("# 注释行\n"
                                                                           "\n"
                                                                           "FOO=bar\n"
                                                                           "export BAZ = 'qux' # 行尾注释\n"
                                                                           "QUOTED=\"a\\nb\"\n"
                                                                           "URL=https://a.b/#frag\n"
                                                                           "NOVALUE\n"));

        CHECK(env.at(QStringLiteral("FOO")) == QStringLiteral("bar"));
        CHECK(env.at(QStringLiteral("BAZ")) == QStringLiteral("qux"));
        CHECK(env.at(QStringLiteral("QUOTED")) == QStringLiteral("a\nb"));
        CHECK(env.at(QStringLiteral("URL")) == QStringLiteral("https://a.b/#frag"));
        CHECK(env.find(QStringLiteral("NOVALUE")) == env.end());
        CHECK(env.find(QStringLiteral("# 注释行")) == env.end());
    }

    TEST_CASE("ValidationStatus：只升不降 + isOK/isFatal")
    {
        ValidationStatus status;
        CHECK(status.isOK());
        CHECK_FALSE(status.isFatal());

        status.setState(ValidationState::Warning);
        CHECK(static_cast<int>(status.state()) == static_cast<int>(ValidationState::Warning));
        status.setState(ValidationState::Info);
        CHECK(static_cast<int>(status.state()) == static_cast<int>(ValidationState::Warning));
        status.setState(ValidationState::Fatal);
        CHECK(status.isFatal());
        CHECK_FALSE(status.isOK());
    }

    TEST_CASE("Parser：问题上报委托给 IProblemReporter")
    {
        struct Reporter : IProblemReporter
        {
            ValidationStatus _status;
            QStringList messages;

            void info(const QString &message) override { messages << QStringLiteral("i:") + message; }
            void warn(const QString &message) override { messages << QStringLiteral("w:") + message; }
            void error(const QString &message) override { messages << QStringLiteral("e:") + message; }
            void fatal(const QString &message) override { messages << QStringLiteral("f:") + message; }
            ValidationStatus &status() override { return _status; }
        };

        auto reporter = std::make_shared<Reporter>();
        Parser parser(reporter);

        parser.warn(QStringLiteral("careful"));
        reporter->status().setState(ValidationState::Error);

        CHECK(reporter->messages == QStringList{QStringLiteral("w:careful")});
        parser.reset();
        CHECK(static_cast<int>(reporter->status().state()) == static_cast<int>(ValidationState::OK));
        CHECK(parser.problemReporter().get() == reporter.get());
    }

    TEST_CASE("MarshalledId：从 Uri = 1 起递增")
    {
        CHECK(static_cast<int>(MarshalledId::Uri) == 1);
        CHECK(static_cast<int>(MarshalledId::Regexp) == 2);
        CHECK(static_cast<int>(MarshalledId::ChatResponsePullRequestPart) == 27);
    }

    TEST_CASE("ReentrancyBarrier：占用期间跳过、抛出、包一层")
    {
        ReentrancyBarrier barrier;
        int entered = 0;

        barrier.runExclusivelyOrSkip([&] {
            ++entered;
            CHECK(barrier.isOccupied());
            barrier.runExclusivelyOrSkip([&] { ++entered; });
        });
        CHECK(entered == 1);
        CHECK_FALSE(barrier.isOccupied());

        CHECK_THROWS_AS(barrier.runExclusivelyOrThrow([&] {
            CHECK_THROWS_AS(barrier.runExclusivelyOrThrow([&] { ++entered; }), BugIndicatingError);
        }),
                        BugIndicatingError);
        CHECK_FALSE(barrier.isOccupied());

        auto wrapped = barrier.makeExclusiveOrSkip([&] { ++entered; });
        wrapped();
        CHECK(entered == 2);
    }

    TEST_CASE("uuid：格式校验与带前缀生成")
    {
        const QString generated = generateUuid();
        CHECK(isUUID(generated));
        CHECK(generated.size() == 36);
        CHECK_FALSE(isUUID(QStringLiteral("not-a-uuid")));

        const QString prefixed = prefixedUuid(QStringLiteral("abc"));
        CHECK(prefixed.startsWith(QStringLiteral("abc-")));
        CHECK(isUUID(prefixed.mid(4)));
    }

    TEST_CASE("jsonc：去注释、保留字符串、去尾逗号")
    {
        const QString content = QStringLiteral("{\n"
                                               "  // 行注释\n"
                                               "  \"url\": \"https://a.b//c\",\n"
                                               "  /* 块注释 */\n"
                                               "  \"n\": [1, 2,],\n"
                                               "}\n");

        const QString stripped = stripComments(content);
        CHECK_FALSE(stripped.contains(QStringLiteral("行注释")));
        CHECK_FALSE(stripped.contains(QStringLiteral("块注释")));
        CHECK(stripped.contains(QStringLiteral("\"https://a.b//c\"")));
        CHECK(stripped.contains(QStringLiteral("\n")));

        const QJsonDocument document = parse(content);
        CHECK(document.object().value(QStringLiteral("url")).toString() == QStringLiteral("https://a.b//c"));
        CHECK(document.object().value(QStringLiteral("n")).toArray().size() == 2);
    }

    TEST_CASE("equals：严格/数组/结构/key/ifDefined")
    {
        CHECK(strictEquals(1, 1));
        CHECK_FALSE(strictEquals(1, 2));

        const EqualityComparer<int> strict = strictEqualsC<int>();
        CHECK(strict(3, 3));
        CHECK_FALSE(strict(3, 4));

        const std::vector<int> left{1, 2, 3};
        const std::vector<int> right{1, 2, 3};
        const std::vector<int> other{1, 2, 4};
        CHECK(arrayEquals(left, right));
        CHECK_FALSE(arrayEquals(left, other));

        const std::vector<QString> upper{QStringLiteral("A"), QStringLiteral("b")};
        const std::vector<QString> lower{QStringLiteral("a"), QStringLiteral("B")};
        CHECK(arrayEquals(upper, lower,
                          [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) == 0; }));

        const EqualityComparer<std::vector<int>> arrayC = arrayEqualsC<int>();
        CHECK(arrayC(left, right));
        CHECK_FALSE(arrayC(left, other));

        const QJsonObject objectA{
            {QStringLiteral("a"), 1}, {QStringLiteral("b"), QJsonArray{1, 2}}, {QStringLiteral("c"), QJsonObject{}}};
        const QJsonObject objectB{
            {QStringLiteral("c"), QJsonObject{}}, {QStringLiteral("b"), QJsonArray{1, 2}}, {QStringLiteral("a"), 1}};
        const QJsonObject objectC{{QStringLiteral("a"), 1}};

        CHECK(structuralEquals(objectA, objectB));
        CHECK_FALSE(structuralEquals(objectA, objectC));
        CHECK(structuralEqualsC()(QJsonArray{1, QJsonArray{2}}, QJsonArray{1, QJsonArray{2}}));

        CHECK(getStructuralKey(objectA) == getStructuralKey(objectB));
        CHECK(getStructuralKey(objectA) != getStructuralKey(objectC));

        CHECK(jsonStringifyEquals(QJsonValue(1), QJsonValue(1)));
        CHECK_FALSE(jsonStringifyEquals(QJsonValue(1), QJsonValue(QStringLiteral("1"))));

        const std::optional<int> some = 7;
        const std::optional<int> none;
        CHECK(equalsIfDefined<int>(some, some, strict));
        CHECK(equalsIfDefined<int>(none, none, strict));
        CHECK_FALSE(equalsIfDefined<int>(some, none, strict));
    }

    TEST_CASE("Iterable：single/reverse/slice/consume/map/filter/reduce")
    {
        using namespace nextpilot::plotscope::base::Iterable;

        CHECK(is(std::vector<int>{1}));
        CHECK_FALSE(is(1));

        CHECK(empty<int>().empty());
        CHECK(single(5).size() == 1);
        CHECK(wrap(std::vector<int>{1, 2}).size() == 2);
        CHECK(wrap(9).front() == 9);
        CHECK(from<int>(nullptr).empty());

        const std::vector<int> numbers{1, 2, 3, 4};
        CHECK(reverse(numbers).front() == 4);
        CHECK(length(numbers) == 4);
        CHECK_FALSE(isEmpty(&numbers));
        CHECK(isEmpty<int>(nullptr));
        CHECK(*first(numbers) == 1);

        CHECK(some(numbers, [](int value, int) { return value == 3; }));
        CHECK_FALSE(some(numbers, [](int value, int) { return value == 9; }));
        CHECK(every(numbers, [](int value, int) { return value > 0; }));
        CHECK(*find(numbers, [](int value) { return value > 2; }) == 3);

        const std::vector<int> evens = filter(numbers, [](int value) { return value % 2 == 0; });
        CHECK(evens.size() == 2);
        CHECK(evens.front() == 2);

        const std::vector<int> doubled = map<int>(numbers, [](int value, int index) { return value * 10 + index; });
        CHECK(doubled[0] == 10);
        CHECK(doubled[3] == 43);

        const std::vector<int> flattened =
            flatMap<int>(std::vector<int>{1, 2}, [](int value, int) { return std::vector<int>{value, value}; });
        CHECK(flattened.size() == 4);

        const std::vector<int> concatenated = concat<int>(std::vector<int>{1, 2}, 3);
        CHECK(concatenated.size() == 3);
        CHECK(concatenated.back() == 3);

        CHECK(reduce<int>(numbers, [](int acc, int value) { return acc + value; }, 0) == 10);

        CHECK(slice(numbers, 1).size() == 3);
        CHECK(slice(numbers, -2).size() == 2);
        CHECK(slice(numbers, 1, 3).size() == 2);

        const auto consumed = consume(numbers, 2);
        CHECK(consumed.first.size() == 2);
        CHECK(consumed.second.size() == 2);
        CHECK(consume(numbers, 0).second.size() == 4);
        CHECK(consume(numbers).second.empty());
    }

    TEST_CASE("ports：随机端口落在 1025..65535")
    {
        for (int i = 0; i < 64; ++i)
        {
            const int port = randomPort();
            CHECK(port >= 1025);
            CHECK(port <= 65535);
        }
    }

    TEST_CASE("media：候选编解码表条数与字段")
    {
        CHECK(supportedVideoFormats.size() == 2);
        CHECK(std::get<0>(supportedVideoFormats.front()) == QStringLiteral("video/mp4;codecs=avc1.42001E"));
        CHECK(std::get<1>(supportedVideoFormats.front()) == QStringLiteral("MP4"));
        CHECK(std::get<2>(supportedVideoFormats.front()) == QStringLiteral("mp4"));

        CHECK(supportedAudioFormats.size() == 5);
        CHECK(std::get<1>(supportedAudioFormats.back()) == QStringLiteral("WAV"));
        CHECK(std::get<2>(supportedAudioFormats.back()) == QStringLiteral("wav"));
    }

    TEST_CASE("keyCodes：映射表与 KeyCodeUtils/ScanCodeUtils")
    {
        CHECK(KeyCodeUtils::toString(KeyCode::KeyA) == QStringLiteral("A"));
        CHECK(KeyCodeUtils::fromString(QStringLiteral("a")) == KeyCode::KeyA);
        CHECK(KeyCodeUtils::fromString(QStringLiteral("no-such-key")) == KeyCode::Unknown);
        CHECK(KeyCodeUtils::toUserSettingsUS(KeyCode::Delete) == QStringLiteral("Delete"));
        CHECK(KeyCodeUtils::toUserSettingsGeneral(KeyCode::Delete) == QStringLiteral("Delete"));
        CHECK(KeyCodeUtils::fromUserSettings(QStringLiteral("Delete")) == KeyCode::Delete);

        CHECK(ScanCodeUtils::lowerCaseToEnum(QStringLiteral("keya")) == ScanCode::KeyA);
        CHECK(ScanCodeUtils::toEnum(QStringLiteral("KeyA")) == ScanCode::KeyA);
        CHECK(ScanCodeUtils::toString(ScanCode::KeyA) == QStringLiteral("KeyA"));
        CHECK(ScanCodeUtils::toEnum(QStringLiteral("NoSuchScanCode")) == ScanCode::None);

        CHECK(IMMUTABLE_CODE_TO_KEY_CODE[static_cast<size_t>(ScanCode::KeyA)] == KeyCode::KeyA);
        CHECK(IMMUTABLE_CODE_TO_KEY_CODE[static_cast<size_t>(ScanCode::ControlLeft)] == KeyCode::Ctrl);
        CHECK(IMMUTABLE_KEY_CODE_TO_CODE[static_cast<size_t>(KeyCode::Enter)] == ScanCode::Enter);
        CHECK(IMMUTABLE_KEY_CODE_TO_CODE[static_cast<size_t>(KeyCode::KeyA)] == ScanCode::KeyA);

        CHECK(EVENT_KEY_CODE_MAP[65] == KeyCode::KeyA);
        CHECK(NATIVE_WINDOWS_KEY_CODE_TO_KEY_CODE.at(QStringLiteral("VK_A")) == KeyCode::KeyA);
        CHECK(SCAN_CODE_STR_TO_EVENT_KEY_CODE.at(QStringLiteral("KeyA")) == 65u);

        CHECK(KeyCodeUtils::toElectronAccelerator(KeyCode::UpArrow).value() == QStringLiteral("Up"));
        CHECK_FALSE(KeyCodeUtils::toElectronAccelerator(KeyCode::Numpad0).has_value());
    }

    TEST_CASE("objects：mixin/equals/distinct/filter/mapValues/cloneAndChange/stableStringify")
    {
        const QJsonObject base{{QStringLiteral("a"), 1}, {QStringLiteral("b"), QJsonObject{{QStringLiteral("x"), 1}}}};
        const QJsonObject overlay{{QStringLiteral("b"), QJsonObject{{QStringLiteral("y"), 2}}}};

        const QJsonObject merged = mixin(base, overlay);
        CHECK(merged.value(QStringLiteral("a")).toInt() == 1);
        CHECK(merged.value(QStringLiteral("b")).toObject().value(QStringLiteral("x")).toInt() == 1);
        CHECK(merged.value(QStringLiteral("b")).toObject().value(QStringLiteral("y")).toInt() == 2);

        CHECK(equals(QJsonValue(base),
                     QJsonValue(QJsonObject{{QStringLiteral("b"), QJsonObject{{QStringLiteral("x"), 1}}},
                                            {QStringLiteral("a"), 1}})));
        CHECK_FALSE(equals(QJsonValue(base), QJsonValue(overlay)));

        const QJsonObject changed{{QStringLiteral("a"), 1}, {QStringLiteral("c"), 3}};
        const QJsonObject delta = distinct(base, changed);
        CHECK(delta.size() == 1);
        CHECK(delta.value(QStringLiteral("c")).toInt() == 3);

        const QJsonObject mixedCase{{QStringLiteral("Alpha"), 7}};
        CHECK(getCaseInsensitive(mixedCase, QStringLiteral("alpha")).toInt() == 7);

        const QJsonObject kept =
            filter(base, [](const QString &key, const QJsonValue &) { return key == QStringLiteral("a"); });
        CHECK(kept.size() == 1);

        const QJsonObject doubled = mapValues(base, [](const QJsonValue &value, const QString &) {
            return value.isDouble() ? QJsonValue(value.toInt() * 2) : value;
        });
        CHECK(doubled.value(QStringLiteral("a")).toInt() == 2);

        const QJsonValue cloned = cloneAndChange(QJsonValue(2), [](const QJsonValue &value) {
            return value.isDouble() && value.toInt() == 2 ? std::optional<QJsonValue>(QJsonValue(3))
                                                          : std::optional<QJsonValue>();
        });
        CHECK(cloned.toInt() == 3);

        CHECK(stableStringify(QJsonValue(QJsonObject{{QStringLiteral("b"), 2}, {QStringLiteral("a"), 1}})) ==
              QStringLiteral("{\"a\":1,\"b\":2}"));
        CHECK(stableStringify(QJsonValue(QJsonArray{1, 2})) == QStringLiteral("[1,2]"));
        CHECK(stableStringify(QJsonValue(5)) == QStringLiteral("5"));
        CHECK(safeStringify(QJsonValue(QStringLiteral("x"))) == QStringLiteral("\"x\""));
    }

    TEST_CASE("keybindings：解码/哈希/相等 与 KeybindingParser")
    {
        using nextpilot::plotscope::foundation::platform::OperatingSystem;

        CHECK_FALSE(decodeKeybinding(0u, OperatingSystem::Windows).has_value());

        const unsigned encoded =
            KeyChord(static_cast<unsigned>(KeyMod::CtrlCmd) | static_cast<unsigned>(KeyCode::KeyA), 0u);
        const auto decoded = decodeKeybinding(encoded, OperatingSystem::Windows);
        REQUIRE(decoded.has_value());
        CHECK(decoded->chords().size() == 1);
        const auto *chord = dynamic_cast<const KeyCodeChord *>(decoded->chords().front().get());
        REQUIRE(chord != nullptr);
        CHECK(chord->ctrlKey());
        CHECK_FALSE(chord->shiftKey());
        CHECK(chord->keyCode() == KeyCode::KeyA);
        CHECK(chord->getHashCode() == QStringLiteral("K1000") + QString::number(static_cast<int>(KeyCode::KeyA)));

        const auto macDecoded = decodeKeybinding(encoded, OperatingSystem::Macintosh);
        REQUIRE(macDecoded.has_value());
        const auto *macChord = dynamic_cast<const KeyCodeChord *>(macDecoded->chords().front().get());
        REQUIRE(macChord != nullptr);
        CHECK_FALSE(macChord->ctrlKey());
        CHECK(macChord->metaKey());

        CHECK_FALSE(decoded->equals(&*macDecoded));

        const auto winDecoded = decodeKeybinding(encoded, OperatingSystem::Windows);
        REQUIRE(winDecoded.has_value());
        CHECK(decoded->equals(&*winDecoded));

        const auto parsed = KeybindingParser::parseKeybinding(QStringLiteral("Ctrl+Shift+A"));
        REQUIRE(parsed.has_value());
        REQUIRE(parsed->chords().size() == 1);
        const auto *parsedChord = dynamic_cast<const KeyCodeChord *>(parsed->chords().front().get());
        REQUIRE(parsedChord != nullptr);
        CHECK(parsedChord->ctrlKey());
        CHECK(parsedChord->shiftKey());
        CHECK(parsedChord->keyCode() == KeyCode::KeyA);

        const auto parsedScan = KeybindingParser::parseKeybinding(QStringLiteral("[KeyA]"));
        REQUIRE(parsedScan.has_value());
        const auto *scanChord = dynamic_cast<const ScanCodeChord *>(parsedScan->chords().front().get());
        REQUIRE(scanChord != nullptr);
        CHECK(scanChord->scanCode() == ScanCode::KeyA);

        CHECK_FALSE(KeybindingParser::parseKeybinding(QString()).has_value());
    }
}
