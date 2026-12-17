// 对位验收：base/common 下 idGenerator / functional / hierarchicalKind /
// stopwatch / range / lazy / numbers / marshallingIds / ime / navigator /
// search / linkedText / controlFlow / uuid / jsonc / envfile / parsers /
// equals / iterator 的成员面。
// 覆盖自增 id、只调用一次包装、层级 kind 的四则关系、计时启停、
// 区间交并补、惰性求值三态与异常重抛、数值工具与滑动窗口、
// 相等比较器族与结构化 key、序列迭代工具。
#include "base/common/buffer.h"
#include "base/common/cache.h"
#include "base/common/collections.h"
#include "base/common/console.h"
#include "base/common/controlFlow.h"
#include "base/common/envfile.h"
#include "base/common/equals.h"
#include "base/common/errorMessage.h"
#include "base/common/functional.h"
#include "base/common/hierarchicalKind.h"
#include "base/common/codicons.h"
#include "base/common/dataTransfer.h"
#include "base/common/date.h"
#include "base/common/extpath.h"
#include "base/common/scrollable.h"
#include "base/common/defaultAccount.h"
#include "base/common/image.h"
#include "base/common/keybindingLabels.h"
#include "base/common/desktopEnvironmentInfo.h"
#include "base/common/managedSettings.h"
#include "base/common/policy.h"
#include "base/common/codiconsUtil.h"
#include "base/common/hotReload.h"
#include "base/common/symbols.h"
#include "base/common/prefixTree.h"
#include "base/common/sseParser.h"
#include "base/common/iconLabels.h"
#include "base/common/types.h"
#include "base/common/uri.h"
#include "base/common/uriIpc.h"
#include "base/common/uriTransformer.h"
#include "base/common/idGenerator.h"
#include "base/common/ime.h"
#include "base/common/iterator.h"
#include "base/common/jsonc.h"
#include "base/common/keyCodes.h"
#include "base/common/keybindingParser.h"
#include "base/common/keybindings.h"
#include "base/common/lazy.h"
#include "base/common/layout.h"
#include "base/common/linkedList.h"
#include "base/common/linkedText.h"
#include "base/common/marshallingIds.h"
#include "base/common/media.h"
#include "base/common/mime.h"
#include "base/common/navigator.h"
#include "base/common/numbers.h"
#include "base/common/objects.h"
#include "base/common/parsers.h"
#include "base/common/performance.h"
#include "base/common/processes.h"
#include "base/common/range.h"
#include "base/common/search.h"
#include "base/common/stopwatch.h"
#include "base/common/media.h"
#include "base/common/jsonSchema.h"
#include "base/common/network.h"
#include "base/common/uriTemplate.h"
#include "base/common/validation.h"
#include "base/common/ports.h"
#include "base/common/uuid.h"
#include "base/common/verifier.h"
#include "base/common/zip.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <doctest/doctest.h>

#include <future>
#include <functional>
#include <optional>
#include <stdexcept>
#include <thread>

#include <vector>

using namespace nextpilot::plotscope::base;
using nextpilot::plotscope::foundation::BugIndicatingError;
using nextpilot::plotscope::foundation::createURITransformer;
using nextpilot::plotscope::foundation::transformAndReviveIncomingURIs;
using nextpilot::plotscope::foundation::transformIncomingURIs;
using nextpilot::plotscope::foundation::transformOutgoingURIs;
using nextpilot::plotscope::foundation::URI;
using nextpilot::plotscope::foundation::UriComponents;
using nextpilot::plotscope::foundation::URITransformer;
using nextpilot::plotscope::foundation::platform::IProcessEnvironment;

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

    // 断言序列按基准 navigator.ts 行为推演：previous 从 start 前进一步即回 start-1，
    // current() 对 index==start-1 / index==end 返回 null。
    TEST_CASE("ArrayNavigator：起点前为 null，next/previous/last 游走")
    {
        ArrayNavigator<QString> nav({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")});

        CHECK_FALSE(nav.current().has_value());
        CHECK(nav.next().value() == QStringLiteral("a"));
        CHECK(nav.next().value() == QStringLiteral("b"));
        CHECK(nav.last().value() == QStringLiteral("c"));
        CHECK_FALSE(nav.next().has_value());
        CHECK(nav.first().value() == QStringLiteral("a"));
        // navigator.ts:36 previous(): index = Math.max(index - 1, start - 1)，
        // 从 first（index=start）再 previous 落到 start-1，current() 判 null。
        CHECK_FALSE(nav.previous().has_value());
        CHECK(nav.last().value() == QStringLiteral("c"));
        CHECK(nav.previous().value() == QStringLiteral("b"));
    }

    TEST_CASE("ArrayNavigator：显式 start/end 窗口")
    {
        // 窗口 [start, end) = [1, 2)：只覆盖 items[1]，next 推进到 end 即回 null（基准行为）。
        ArrayNavigator<QString> nav({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")}, 1, 2);

        // navigator.ts:14 end 为排他边界，窗口只含 index 1；current() 在 index==start-1 或 index==end 时为 null。
        CHECK(nav.first().value() == QStringLiteral("b"));
        CHECK(nav.last().value() == QStringLiteral("b"));
        CHECK_FALSE(nav.next().has_value());
        CHECK(nav.previous().value() == QStringLiteral("b"));
        CHECK_FALSE(nav.previous().has_value());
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
        // 基准 envfile.ts：引号外的 # 一律视为行尾注释（未加引号的 URL 值在 # 处截断），
        // 引号内的 # 保留。
        const std::map<QString, QString> env = parseEnvFile(QStringLiteral("# 注释行\n"
                                                                           "\n"
                                                                           "FOO=bar\n"
                                                                           "export BAZ = 'qux' # 行尾注释\n"
                                                                           "QUOTED=\"a\\nb\"\n"
                                                                           "URL=https://a.b/#frag\n"
                                                                           "ENCLOSED=\"https://a.b/#frag\"\n"
                                                                           "NOVALUE\n"));

        CHECK(env.at(QStringLiteral("FOO")) == QStringLiteral("bar"));
        CHECK(env.at(QStringLiteral("BAZ")) == QStringLiteral("qux"));
        CHECK(env.at(QStringLiteral("QUOTED")) == QStringLiteral("a\nb"));
        // envfile.ts:63 引号外的 `#` 起即注释，故 https 里的 fragment 被截掉；引号内的 # 保留。
        CHECK(env.at(QStringLiteral("URL")) == QStringLiteral("https://a.b/"));
        CHECK(env.at(QStringLiteral("ENCLOSED")) == QStringLiteral("https://a.b/#frag"));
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
        // parsers.ts ValidationStatus 的 state setter 只升不降，reset() 里赋 OK 不生效，状态仍是 Error。
        CHECK(static_cast<int>(reporter->status().state()) == static_cast<int>(ValidationState::Error));
        CHECK(parser.problemReporter().get() == reporter.get());
    }

    TEST_CASE("MarshalledId：从 Uri = 1 起递增")
    {
        CHECK(static_cast<int>(MarshalledId::Uri) == 1);
        CHECK(static_cast<int>(MarshalledId::Regexp) == 2);
        CHECK(static_cast<int>(MarshalledId::ChatResponsePullRequestPart) == 26);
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

        // 再入调用直接抛 BugIndicatingError 并从 runner 传播（controlFlow.ts:37 runExclusivelyOrThrow），
        // 外层 catch(...) 复位占用态后重抛，由外层 CHECK_THROWS_AS 捕获。
        CHECK_THROWS_AS(barrier.runExclusivelyOrThrow([&] { barrier.runExclusivelyOrThrow([&] { ++entered; }); }),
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

        // 基准 keyCodes.ts 映射表：KeyA 行 immutable=0（依赖布局，不进 IMMUTABLE 表）；
        // ControlLeft immutable=1 进 CODE_TO_KEY_CODE，但 Ctrl 是修饰键不进 KEY_CODE_TO_CODE；
        // Escape immutable=1 且非修饰，两表都进。
        CHECK(IMMUTABLE_CODE_TO_KEY_CODE[static_cast<size_t>(ScanCode::KeyA)] == KeyCode::DependsOnKbLayout);
        CHECK(IMMUTABLE_CODE_TO_KEY_CODE[static_cast<size_t>(ScanCode::ControlLeft)] == KeyCode::Ctrl);
        CHECK(IMMUTABLE_CODE_TO_KEY_CODE[static_cast<size_t>(ScanCode::Escape)] == KeyCode::Escape);
        CHECK(IMMUTABLE_KEY_CODE_TO_CODE[static_cast<size_t>(KeyCode::Enter)] == ScanCode::Enter);
        CHECK(IMMUTABLE_KEY_CODE_TO_CODE[static_cast<size_t>(KeyCode::KeyA)] == ScanCode::DependsOnKbLayout);
        CHECK(IMMUTABLE_KEY_CODE_TO_CODE[static_cast<size_t>(KeyCode::Escape)] == ScanCode::Escape);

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

    TEST_CASE("collections：groupBy/diffSets/equalSets/diffMaps/intersection/SetWithKey")
    {
        const std::vector<int> numbers{1, 2, 3, 4, 5};
        const auto grouped = groupBy<QString>(
            numbers, [](int value) { return value % 2 == 0 ? QStringLiteral("even") : QStringLiteral("odd"); });
        CHECK(grouped.at(QStringLiteral("even")).size() == 2);
        CHECK(grouped.at(QStringLiteral("odd")).size() == 3);

        const auto groupedMap = groupByMap<int>(numbers, [](int value) { return value % 2; });
        CHECK(groupedMap.at(0).size() == 2);

        const std::set<int> before{1, 2, 3};
        const std::set<int> after{3, 4};
        const auto setDiff = diffSets(before, after);
        CHECK(setDiff.first.size() == 2);
        CHECK(setDiff.second.size() == 1);
        CHECK(setDiff.second.front() == 4);

        CHECK(equalSets(std::set<int>{1, 2}, std::set<int>{2, 1}));
        CHECK_FALSE(equalSets(std::set<int>{1}, std::set<int>{1, 2}));

        const std::map<QString, int> mapBefore{{QStringLiteral("a"), 1}, {QStringLiteral("b"), 2}};
        const std::map<QString, int> mapAfter{{QStringLiteral("b"), 9}, {QStringLiteral("c"), 3}};
        const auto mapDiff = diffMaps(mapBefore, mapAfter);
        CHECK(mapDiff.first.size() == 1);
        CHECK(mapDiff.first.front() == 1);
        CHECK(mapDiff.second.size() == 1);
        CHECK(mapDiff.second.front() == 3);

        const std::set<int> common = intersection(before, std::vector<int>{2, 3, 9});
        CHECK(common.size() == 2);
        CHECK(common.count(3) == 1);

        SetWithKey<QString> keys({QStringLiteral("Ab"), QStringLiteral("ab"), QStringLiteral("Cd")},
                                 [](const QString &value) { return value.toLower(); });
        CHECK(keys.size() == 2);
        CHECK(keys.has(QStringLiteral("AB")));
        keys.add(QStringLiteral("AB"));
        CHECK(keys.size() == 2);
        CHECK(keys.values().front() == QStringLiteral("AB"));
        CHECK(keys.remove(QStringLiteral("cd")));
        CHECK_FALSE(keys.remove(QStringLiteral("cd")));
        CHECK(keys.size() == 1);
        keys.clear();
        CHECK(keys.size() == 0);
    }

    TEST_CASE("linkedList：push/unshift/shift/pop/peek/摘除闭包")
    {
        LinkedList<int> list;
        CHECK(list.isEmpty());
        CHECK_FALSE(list.pop().has_value());

        list.push(1);
        list.push(2);
        list.unshift(0);
        CHECK(list.size() == 3);
        CHECK(list.values() == std::vector<int>{0, 1, 2});
        CHECK(*list.peek() == 2);

        CHECK(*list.shift() == 0);
        CHECK(*list.pop() == 2);
        CHECK(list.size() == 1);
        CHECK(list.values() == std::vector<int>{1});

        std::function<void()> remove = list.push(7);
        CHECK(list.size() == 2);
        remove();
        remove();
        CHECK(list.size() == 1);
        CHECK(list.values() == std::vector<int>{1});

        list.clear();
        CHECK(list.isEmpty());
        CHECK(list.size() == 0);
    }

    TEST_CASE("mime：扩展名映射 / 归一化 / 文本流判定")
    {
        CHECK(Mimes::text == QStringLiteral("text/plain"));
        CHECK(Mimes::unknown == QStringLiteral("application/unknown"));

        CHECK(getMediaMime(QStringLiteral("/a/b/pic.PNG")).value() == QStringLiteral("image/png"));
        CHECK_FALSE(getMediaMime(QStringLiteral("/a/b/pic.unknown-ext")).has_value());
        CHECK(getMediaOrTextMime(QStringLiteral("/a/b/readme.TXT")).value() == QStringLiteral("text/plain"));
        CHECK(getMediaOrTextMime(QStringLiteral("/a/b/movie.mp4")).value() == QStringLiteral("video/mp4"));
        CHECK(getExtensionForMimeType(QStringLiteral("image/jpeg")).value() == QStringLiteral(".jpe"));
        CHECK(getExtensionForMimeType(QStringLiteral("text/csv")).value() == QStringLiteral(".csv"));
        CHECK_FALSE(getExtensionForMimeType(QStringLiteral("no/such")).has_value());

        CHECK(normalizeMimeType(QStringLiteral("Text/HTML;Charset=UTF-8")) ==
              QStringLiteral("text/html;Charset=UTF-8"));
        CHECK(normalizeMimeType(QStringLiteral("TEXT/PLAIN")) == QStringLiteral("text/plain"));
        CHECK(normalizeMimeType(QStringLiteral("not-a-mime")) == QStringLiteral("not-a-mime"));
        CHECK_FALSE(normalizeMimeType(QStringLiteral("not-a-mime"), true).has_value());
        CHECK(normalizeMimeType(QStringLiteral("IMAGE/PNG"), true).value() == QStringLiteral("image/png"));

        CHECK(isTextStreamMime(QStringLiteral("application/vnd.code.notebook.stdout")));
        CHECK_FALSE(isTextStreamMime(QStringLiteral("text/plain")));
    }

    TEST_CASE("layout：一维 ok/flipped/overlap 与二维翻转")
    {
        // anchor 在视口 0..100 内 offset=30 size=20
        const ILayoutAnchor before{30, 20, std::nullopt, LayoutAnchorPosition::Before};
        const ILayoutResult okAfter = layout(100, 40, before);
        CHECK(okAfter.position == 50);
        CHECK(okAfter.result == QStringLiteral("ok"));

        // 视口只剩 20，视图 40 放不下 → 翻到 anchor 之前
        const ILayoutResult flipped =
            layout(100, 40, ILayoutAnchor{60, 20, std::nullopt, LayoutAnchorPosition::Before});
        CHECK(flipped.position == 20);
        CHECK(flipped.result == QStringLiteral("flipped"));

        // 前后都放不下 → overlap 贴视口末端
        const ILayoutResult overlap = layout(100, 120, before);
        CHECK(overlap.position == 0);
        CHECK(overlap.result == QStringLiteral("overlap"));

        // position=After（基准 else 分支）放得下即贴 anchor 之前
        const ILayoutResult afterBranch =
            layout(100, 20, ILayoutAnchor{50, 20, std::nullopt, LayoutAnchorPosition::After});
        CHECK(afterBranch.position == 30);
        CHECK(afterBranch.result == QStringLiteral("ok"));

        // ALIGN 模式下 before/after 边界都用 offset
        const ILayoutResult aligned =
            layout(100, 10, ILayoutAnchor{20, 30, LayoutAnchorMode::ALIGN, LayoutAnchorPosition::Before});
        CHECK(aligned.position == 20);

        const IRect viewport{0, 0, 200, 200};
        const IRect anchor{50, 50, 20, 20};
        const ILayout2DResult byDefault = layout2d(viewport, ISize{40, 30}, anchor);
        CHECK(byDefault.anchorAlignment == AnchorAlignment::LEFT);
        CHECK(byDefault.anchorPosition == AnchorPosition::BELOW);
        CHECK(byDefault.top == 70);
        CHECK(byDefault.left == 50);

        ILayout2DOptions options;
        options.anchorPosition = AnchorPosition::ABOVE;
        const ILayout2DResult above = layout2d(viewport, ISize{40, 30}, anchor, &options);
        CHECK(above.top == 20);
    }

    TEST_CASE("processes：环境变量清洗与危险变量移除")
    {
        IProcessEnvironment env{{QStringLiteral("ELECTRON_RUN_AS_NODE"), QStringLiteral("1")},
                                {QStringLiteral("VSCODE_PORTABLE"), QStringLiteral("p")},
                                {QStringLiteral("VSCODE_PID"), QStringLiteral("9")},
                                {QStringLiteral("PATH"), QStringLiteral("/bin")},
                                {QStringLiteral("DEBUG"), QStringLiteral("1")},
                                {QStringLiteral("ld_preload"), QStringLiteral("x")}};

        sanitizeProcessEnvironment(env, {QStringLiteral("ELECTRON_KEEP")});
        CHECK_FALSE(env.count(QStringLiteral("ELECTRON_RUN_AS_NODE")) == 1);
        CHECK(env.count(QStringLiteral("VSCODE_PORTABLE")) == 1);
        CHECK(env.count(QStringLiteral("VSCODE_PID")) == 0);
        CHECK(env.count(QStringLiteral("PATH")) == 1);

        removeDangerousEnvVariables(&env);
        CHECK(env.count(QStringLiteral("DEBUG")) == 0);
        CHECK(env.count(QStringLiteral("ld_preload")) == 0);
        CHECK(env.count(QStringLiteral("PATH")) == 1);

        removeDangerousEnvVariables(nullptr); // 基准 undefined 分支

        const Executable executable{QStringLiteral("ls"), false, {QStringLiteral("-a")}, std::nullopt};
        CHECK(executable.args.size() == 1);
        CHECK(static_cast<int>(Source::stdout_) == 0);
        CHECK(static_cast<int>(TerminateResponseCode::ProcessNotFound) == 3);
    }

    TEST_CASE("performance：mark/clearMarks/getMarks 与 timeOrigin 保留")
    {
        clearMarks();
        mark(QStringLiteral("first"), 100);
        mark(QStringLiteral("second"), 200);
        REQUIRE(getMarks().size() == 2);
        CHECK(getMarks().front().name == QStringLiteral("first"));
        CHECK(getMarks().front().startTime == 100);

        clearMarks(QStringLiteral("first"));
        REQUIRE(getMarks().size() == 1);
        CHECK(getMarks().front().name == QStringLiteral("second"));

        mark(QStringLiteral("third"));
        CHECK(getMarks().size() == 2);

        clearMarks();
        CHECK(getMarks().empty());
    }

    TEST_CASE("console：远端日志判定 / parse / getFirstFrame")
    {
        const QJsonObject entry{{QStringLiteral("type"), QStringLiteral("log")},
                                {QStringLiteral("severity"), QStringLiteral("warn")},
                                {QStringLiteral("arguments"), QStringLiteral("[]")}};
        CHECK(isRemoteConsoleLog(entry));
        CHECK_FALSE(isRemoteConsoleLog(QJsonObject{{QStringLiteral("type"), 1}}));

        IRemoteConsoleLog log{QStringLiteral("log"), QStringLiteral("error"),
                              QStringLiteral("[1,\"text\",{\"__$stack\":\"at c:\\\\a\\\\b.js:3:7\"}]")};
        const auto parsed = parse(log);
        REQUIRE(parsed.first.size() == 2);
        CHECK(parsed.first.front().toInt() == 1);
        CHECK(parsed.first.back().toString() == QStringLiteral("text"));
        REQUIRE(parsed.second.has_value());

        const auto frame = getFirstFrame(parsed.second);
        REQUIRE(frame.has_value());
        CHECK(frame->uri.toString().contains(QStringLiteral("b.js")));
        CHECK(frame->line == 3);
        CHECK(frame->column == 7);

        CHECK_FALSE(getFirstFrame(std::optional<QString>()).has_value());
        CHECK(findFirstFrame(std::optional<QString>(QStringLiteral("at a\nat b"))).value() == QStringLiteral("at a"));

        log.arguments = QStringLiteral("not-json");
        const auto fallback = parse(log);
        CHECK(fallback.first.size() == 2);
        CHECK(fallback.first.front().toString() == QStringLiteral("Unable to log remote console arguments"));
        CHECK_FALSE(fallback.second.has_value());
    }

    TEST_CASE("cache：identity / LRUCachedFunction / CachedFunction / WeakCachedFunction")
    {
        CHECK(identity(7) == 7);
        CHECK(identity(QStringLiteral("x")) == QStringLiteral("x"));

        int runs = 0;
        LRUCachedFunction<int, int> lru([&runs](const int &arg) {
            ++runs;
            return arg * 2;
        });
        CHECK(lru.get(3) == 6);
        CHECK(lru.get(3) == 6);
        CHECK(runs == 1);
        CHECK(lru.get(4) == 8);
        CHECK(runs == 2);
        CHECK(lru.get(3) == 6);
        CHECK(runs == 3); // 只缓存最后一条键值

        int cachedRuns = 0;
        CachedFunction<int, int> cached([&cachedRuns](const int &arg) {
            ++cachedRuns;
            return arg + 1;
        });
        CHECK(cached.get(1) == 2);
        CHECK(cached.get(1) == 2);
        CHECK(cachedRuns == 1);
        CHECK(cached.cachedValues().size() == 1);

        int weakRuns = 0;
        WeakCachedFunction<int, int> weak([&weakRuns](const int &arg) {
            ++weakRuns;
            return arg - 1;
        });
        CHECK(weak.get(5) == 4);
        CHECK(weak.get(5) == 4);
        CHECK(weakRuns == 1);

        ICacheOptions<int> options{[](const int &arg) { return QVariant(arg % 2); }};
        int keyedRuns = 0;
        CachedFunction<int, int> keyed(options, [&keyedRuns](const int &arg) {
            ++keyedRuns;
            return arg * 10;
        });
        CHECK(keyed.get(1) == 10);
        CHECK(keyed.get(3) == 10); // 同一缓存键
        CHECK(keyedRuns == 1);
    }

    TEST_CASE("cache：Cache::get 复用同一 promise，dispose 后重新计算")
    {
        int starts = 0;
        Cache<int> cache([&starts](const nextpilot::plotscope::foundation::CancellationToken &) {
            ++starts;
            std::promise<int> promise;
            promise.set_value(42);
            return promise.get_future().share();
        });

        auto first = cache.get();
        auto second = cache.get();
        CHECK(first.promise.get() == 42);
        CHECK(second.promise.get() == 42);
        CHECK(starts == 1);

        first.dispose();
        auto third = cache.get();
        CHECK(third.promise.get() == 42);
        CHECK(starts == 2);
    }

    TEST_CASE("errorMessage：字符串/数组/系统错误/堆栈 与带动作错误")
    {
        CHECK(toErrorMessage() ==
              QStringLiteral("An unknown error occurred. Please consult the log for more details."));
        CHECK(toErrorMessage(QJsonValue(QStringLiteral("boom"))) == QStringLiteral("boom"));
        CHECK(toErrorMessage(QJsonValue(QJsonObject{{QStringLiteral("message"), QStringLiteral("m")}})) ==
              QStringLiteral("m"));

        const QJsonArray many{QStringLiteral("first"), QJsonValue(), QStringLiteral("second")};
        CHECK(toErrorMessage(QJsonValue(many)) == QStringLiteral("first (2 errors in total)"));

        const QJsonObject systemError{{QStringLiteral("code"), QStringLiteral("ENOENT")},
                                      {QStringLiteral("errno"), -2},
                                      {QStringLiteral("syscall"), QStringLiteral("open")},
                                      {QStringLiteral("message"), QStringLiteral("no such file")}};
        // 基准 errorMessage.ts:80-86：没有 stack 就不进 exceptionToErrorMessage，直接取 message。
        CHECK(toErrorMessage(QJsonValue(systemError)) == QStringLiteral("no such file"));

        const QJsonObject systemErrorWithStack{{QStringLiteral("code"), QStringLiteral("ENOENT")},
                                               {QStringLiteral("errno"), -2},
                                               {QStringLiteral("syscall"), QStringLiteral("open")},
                                               {QStringLiteral("message"), QStringLiteral("no such file")},
                                               {QStringLiteral("stack"), QStringLiteral("frame1\nframe2")}};
        // 基准 errorMessage.ts:11-17 + :35-36：带 stack 走 detectSystemErrorMessage，系统错误用固定文案。
        CHECK(toErrorMessage(QJsonValue(systemErrorWithStack)) ==
              QStringLiteral("A system error occurred (no such file)"));

        const QJsonObject uncError{{QStringLiteral("code"), QStringLiteral("ERR_UNC_HOST_NOT_ALLOWED")},
                                   {QStringLiteral("message"), QStringLiteral("UNC blocked")}};
        CHECK(toErrorMessage(QJsonValue(uncError)).startsWith(QStringLiteral("UNC blocked")));

        const QJsonObject withStack{
            {QStringLiteral("message"), QStringLiteral("bad")},
            {QStringLiteral("stack"), QJsonArray{QStringLiteral("frame1"), QStringLiteral("frame2")}}};
        CHECK(toErrorMessage(QJsonValue(withStack)) == QStringLiteral("bad"));
        CHECK(toErrorMessage(QJsonValue(withStack), true) == QStringLiteral("bad: frame1\nframe2"));

        const QJsonObject withDetail{
            {QStringLiteral("detail"), QJsonObject{{QStringLiteral("error"), QJsonObject{{QStringLiteral("message"),
                                                                                          QStringLiteral("inner")}}}}}};
        CHECK(toErrorMessage(QJsonValue(withDetail)) == QStringLiteral("inner"));

        const std::vector<IAction> actions{IAction{QStringLiteral("a"), QStringLiteral("A"), QStringLiteral("A")}};
        const IErrorWithActions created = createErrorWithActions(QStringLiteral("failed"), actions);
        CHECK(created.message == QStringLiteral("failed"));
        CHECK(created.actions.size() == 1);
        CHECK(isErrorWithActions(
            QJsonObject{{QStringLiteral("message"), QStringLiteral("x")}, {QStringLiteral("actions"), QJsonArray{}}}));
        CHECK_FALSE(isErrorWithActions(QJsonObject{{QStringLiteral("message"), QStringLiteral("x")}}));
    }

    TEST_CASE("verifier：布尔/数值/集合/枚举/对象 校验回落默认值")
    {
        BooleanVerifier booleanVerifier(false);
        CHECK(booleanVerifier.verify(QVariant(true)));
        CHECK_FALSE(booleanVerifier.verify(QVariant(QStringLiteral("true"))));

        NumberVerifier numberVerifier(-1.0);
        CHECK(numberVerifier.verify(QVariant(2.5)) == 2.5);
        CHECK(numberVerifier.verify(QVariant(7)) == 7.0);
        CHECK(numberVerifier.verify(QVariant(QStringLiteral("7"))) == -1.0);

        SetVerifier<int> setVerifier(QSet<int>{});
        CHECK(setVerifier.verify(QVariant::fromValue(QSet<int>{1, 2})).size() == 2);
        CHECK(setVerifier.verify(QVariant(1)).isEmpty());

        EnumVerifier<QString> enumVerifier(QStringLiteral("off"), {QStringLiteral("on"), QStringLiteral("off")});
        CHECK(enumVerifier.verify(QVariant(QStringLiteral("on"))) == QStringLiteral("on"));
        CHECK(enumVerifier.verify(QVariant(QStringLiteral("nope"))) == QStringLiteral("off"));

        std::map<QString, std::function<QVariant(const QVariant &)>> fieldVerifiers;
        BooleanVerifier fieldBoolean(false);
        NumberVerifier fieldNumber(0.0);
        fieldVerifiers.insert({QStringLiteral("enabled"), [&fieldBoolean](const QVariant &value) {
                                   return QVariant(fieldBoolean.verify(value));
                               }});
        fieldVerifiers.insert({QStringLiteral("count"),
                               [&fieldNumber](const QVariant &value) { return QVariant(fieldNumber.verify(value)); }});

        ObjectVerifier<QVariantMap> objectVerifier(QVariantMap{}, fieldVerifiers);
        const QVariantMap verified = objectVerifier.verify(
            QVariant(QVariantMap{{QStringLiteral("enabled"), true}, {QStringLiteral("count"), QStringLiteral("bad")}}));
        CHECK(verified.value(QStringLiteral("enabled")).toBool());
        CHECK(verified.value(QStringLiteral("count")).toDouble() == 0.0);

        const QVariantMap fallback = objectVerifier.verify(QVariant(QStringLiteral("not-an-object")));
        CHECK(fallback.isEmpty());

        const QVariantMap direct = verifyObject<QVariantMap>(fieldVerifiers, QVariantMap{});
        CHECK(direct.size() == 2);
    }

    TEST_CASE("buffer：VSBuffer 构造/切片/拼接/比较与整数读写")
    {
        const VSBuffer hello = VSBuffer::fromString(QStringLiteral("hello"));
        CHECK(hello.byteLength == 5);
        CHECK(hello.toString() == QStringLiteral("hello"));
        CHECK(byteLength(QStringLiteral("中文")) == 6);

        const VSBuffer wrapped = VSBuffer::wrap(QByteArray("hello"));
        CHECK(wrapped.equals(hello));
        CHECK(wrapped.clone().equals(hello));
        CHECK_FALSE(wrapped.equals(VSBuffer::fromString(QStringLiteral("hell"))));

        CHECK(hello.slice(1, 3).toString() == QStringLiteral("el"));
        CHECK(hello.slice(2).toString() == QStringLiteral("llo"));
        CHECK(hello.indexOf(VSBuffer::fromString(QStringLiteral("ll"))) == 2);
        CHECK(hello.indexOf(QByteArray("z")) == -1);

        const VSBuffer concat =
            VSBuffer::concat({VSBuffer::fromString(QStringLiteral("he")), VSBuffer::fromString(QStringLiteral("llo"))});
        CHECK(concat.byteLength == 5);
        CHECK(concat.toString() == QStringLiteral("hello"));

        VSBuffer zeros = VSBuffer::alloc(4);
        CHECK(zeros.byteLength == 4);
        zeros.writeUInt32LE(0x01020304u, 0);
        CHECK(zeros.readUInt32LE(0) == 0x01020304u);
        CHECK(zeros.readUInt32BE(0) == 0x04030201u);
        zeros.writeUInt32BE(0x11223344u, 0);
        CHECK(zeros.readUInt32BE(0) == 0x11223344u);
        zeros.writeUInt8(0x7f, 0);
        CHECK(zeros.readUInt8(0) == 0x7f);
        writeUInt16LE(zeros.buffer, 0xabcd, 2);
        CHECK(readUInt16LE(zeros.buffer, 2) == 0xabcd);

        CHECK(VSBuffer::fromByteArray({104, 105}).toString() == QStringLiteral("hi"));
        CHECK_FALSE(VSBuffer::isNativeBuffer(hello));
    }

    TEST_CASE("buffer：base64 / hex 编解码互逆")
    {
        const VSBuffer plain = VSBuffer::fromString(QStringLiteral("abc"));
        CHECK(encodeBase64(plain) == QStringLiteral("YWJj"));
        CHECK(decodeBase64(QStringLiteral("YWJj")).toString() == QStringLiteral("abc"));
        CHECK(encodeBase64(VSBuffer::fromString(QStringLiteral("ab")), false) == QStringLiteral("YWI"));
        // 基准 buffer 大小 floor(len*3/4)（len=3 → 2 字节），unpadded 输入 "YWI" 写入 2 字节，
        // unpadded=bufi=2（补尾前取值），slice(0, 2) → "ab"。
        CHECK(decodeBase64(QStringLiteral("YWI")).toString() == QStringLiteral("ab"));
        CHECK(encodeBase64(VSBuffer::fromString(QStringLiteral("a")), true, true) == QStringLiteral("YQ=="));
        CHECK_FALSE(decodeBase64(QStringLiteral("YQ==")).toString().isEmpty());

        CHECK(encodeHex(plain) == QStringLiteral("616263"));
        CHECK(decodeHex(QStringLiteral("616263")).toString() == QStringLiteral("abc"));
        CHECK(decodeHex(QStringLiteral("4A4b")).toString() == QStringLiteral("JK"));
        CHECK_THROWS_AS(decodeHex(QStringLiteral("abc")), std::runtime_error);
        CHECK_THROWS_AS(decodeHex(QStringLiteral("zz")), std::runtime_error);
        CHECK_THROWS_AS(decodeBase64(QStringLiteral("!!!!")), std::runtime_error);
    }

    TEST_CASE("zip：单条目结构、条数与路径约束")
    {
        const std::vector<std::pair<QString, VSBuffer>> files{
            {QStringLiteral("dir/a.txt"), VSBuffer::fromString(QStringLiteral("data"))}};
        const VSBuffer archive = createZip(files);
        REQUIRE(archive.byteLength > 22);
        // 本地文件头签名
        CHECK(archive.readUInt32LE(0) == 0x04034b50u);
        // 末尾中央目录结束签名
        CHECK(archive.readUInt32LE(archive.byteLength - 22) == 0x06054b50u);
        CHECK(archive.readUInt32LE(14) != 0); // crc32 已写入

        CHECK_THROWS_AS(createZip({{QStringLiteral("a.txt"), VSBuffer::fromString(QStringLiteral("x"))},
                                   {QStringLiteral("a.txt"), VSBuffer::fromString(QStringLiteral("y"))}}),
                        std::runtime_error);
        CHECK_THROWS_AS(createZip({{QStringLiteral("./a.txt"), VSBuffer::fromString(QStringLiteral("x"))}}),
                        std::runtime_error);
        CHECK_THROWS_AS(createZip({{QStringLiteral("dir\\a.txt"), VSBuffer::fromString(QStringLiteral("x"))}}),
                        std::runtime_error);
    }

    TEST_CASE("iconLabels：转义/剥离/解析/无障碍文案与图标感知模糊匹配")
    {
        CHECK(escapeIcons(QStringLiteral("a $(zap) b")) == QStringLiteral("a \\$(zap) b"));
        CHECK(escapeIcons(QStringLiteral("a \\$(zap) b")) == QStringLiteral("a \\$(zap) b"));

        CHECK(markdownEscapeEscapedIcons(QStringLiteral("a \\$(zap)")) == QStringLiteral("a \\\\$(zap)"));

        // 基准 iconLabels.ts:35 的替换值是 `preWhitespace || postWhitespace || ''`，图标后的空白会被保留。
        CHECK(stripIcons(QStringLiteral("$(zap) hello")) == QStringLiteral(" hello"));
        CHECK(stripIcons(QStringLiteral("hello $(zap) world")) == QStringLiteral("hello world"));
        CHECK(stripIcons(QStringLiteral("plain")) == QStringLiteral("plain"));

        CHECK(getCodiconAriaLabel(QStringLiteral("$(zap)Fast")) == QStringLiteral("zap Fast"));

        const IParsedLabelWithIcons parsed = parseLabelWithIcons(QStringLiteral("abc $(zap)xyz"));
        CHECK(parsed.text == QStringLiteral("abc xyz"));
        REQUIRE(parsed.iconOffsets.has_value());
        REQUIRE(parsed.iconOffsets->size() == 7);
        CHECK(parsed.iconOffsets->front() == 0);
        CHECK((*parsed.iconOffsets)[3] == 0);
        CHECK((*parsed.iconOffsets)[4] == 6);

        const auto matched = matchesFuzzyIconAware(QStringLiteral("xyz"), parsed);
        REQUIRE(matched.has_value());
        CHECK(matched->front().start == 10); // 图标 6 字符偏移计入
        CHECK(matched->front().end == 13);

        const IParsedLabelWithIcons plain = parseLabelWithIcons(QStringLiteral("xyz"));
        const auto plainMatched = matchesFuzzyIconAware(QStringLiteral("xyz"), plain);
        REQUIRE(plainMatched.has_value());
        CHECK(plainMatched->front().start == 0);
    }

    TEST_CASE("types：值域判定 / 断言工具 / 键存在性")
    {
        CHECK(isString(QVariant(QStringLiteral("x"))));
        CHECK_FALSE(isString(QVariant(1)));
        CHECK(isNumber(QVariant(1.5)));
        CHECK_FALSE(isNumber(QVariant(qQNaN())));
        CHECK_FALSE(isNumber(QVariant(QStringLiteral("1"))));
        CHECK(isBoolean(QVariant(true)));
        CHECK_FALSE(isBoolean(QVariant(1)));

        CHECK(isStringArray(QVariant(QStringList{QStringLiteral("a"), QStringLiteral("b")})));
        CHECK_FALSE(isStringArray(QVariant(QVariantList{QVariant(1)})));

        CHECK(isObject(QVariant(QVariantMap{})));
        CHECK_FALSE(isObject(QVariant(QVariantList{})));
        CHECK(isEmptyObject(QVariant(QVariantMap{})));
        CHECK_FALSE(isEmptyObject(QVariant(QVariantMap{{QStringLiteral("a"), 1}})));

        CHECK(isUndefined(QVariant()));
        CHECK(isUndefinedOrNull(QVariant::fromValue(nullptr)));
        CHECK_FALSE(isUndefinedOrNull(QVariant(0)));
        CHECK(isDefined(QVariant(0)));

        CHECK_THROWS_AS(assertType(false), std::runtime_error);
        CHECK_THROWS_AS(assertType(false, QStringLiteral("number")), std::runtime_error);
        CHECK_NOTHROW(assertType(true));

        CHECK(assertReturnsDefined(QVariant(3)).toInt() == 3);
        CHECK_THROWS_AS(assertReturnsDefined(QVariant()), std::runtime_error);
        CHECK_THROWS_AS(assertDefined(QVariant::fromValue(nullptr), QStringLiteral("must be defined")),
                        std::runtime_error);
        CHECK(assertReturnsAllDefined({QVariant(1), QVariant(2)}).size() == 2);
        CHECK_THROWS_AS(assertReturnsAllDefined({QVariant(1), QVariant()}), std::runtime_error);

        CHECK(isOneOf(QStringLiteral("a"), std::vector<QString>{QStringLiteral("a"), QStringLiteral("b")}));
        CHECK_FALSE(isOneOf(QStringLiteral("c"), std::vector<QString>{QStringLiteral("a")}));

        CHECK(upcast<QString>(QStringLiteral("x")) == QStringLiteral("x"));
        typeCheck<QString>(QStringLiteral("x"));

        CHECK(hasKey(QVariantMap{{QStringLiteral("a"), 1}, {QStringLiteral("b"), 2}},
                     QVariantMap{{QStringLiteral("a"), true}}));
        CHECK_FALSE(hasKey(QVariantMap{{QStringLiteral("a"), 1}}, QVariantMap{{QStringLiteral("z"), true}}));
    }

    TEST_CASE("codiconsUtil：图标字符登记与未知引用")
    {
        const ThemeIcon icon = registerIcon(QStringLiteral("test-bolt"), QVariant(0xe900));
        CHECK(icon.id == QStringLiteral("test-bolt"));
        CHECK(getCodiconFontCharacters().at(QStringLiteral("test-bolt")) == 0xe900);

        const ThemeIcon alias = registerIcon(QStringLiteral("test-bolt-alias"), QVariant(QStringLiteral("test-bolt")));
        CHECK(alias.id == QStringLiteral("test-bolt-alias"));
        CHECK(getCodiconFontCharacters().at(QStringLiteral("test-bolt-alias")) == 0xe900);

        CHECK_THROWS_AS(registerIcon(QStringLiteral("test-missing"), QVariant(QStringLiteral("nope"))),
                        std::runtime_error);
    }

    TEST_CASE("uri：from / toJSON / revive 与 uriTransformer 远程本地互转")
    {
        const UriComponents components{QStringLiteral("file"), std::nullopt, QStringLiteral("/tmp/a.txt"), std::nullopt,
                                       std::nullopt};
        const URI uri = URI::from(components);
        CHECK(uri.toString() == QStringLiteral("file:/tmp/a.txt"));
        CHECK(uri.toJSON().scheme == components.scheme);
        CHECK(uri.toJSON().path == components.path);
        CHECK(URI::revive(uri) == uri);
        CHECK(URI::revive(components) == uri);

        URITransformer transformer = createURITransformer(QStringLiteral("ssh-remote+box"));
        CHECK(transformer.transformOutgoingScheme(QStringLiteral("file")) == QStringLiteral("vscode-remote"));
        CHECK(transformer.transformOutgoingScheme(QStringLiteral("vscode-local")) == QStringLiteral("file"));
        CHECK(transformer.transformOutgoingScheme(QStringLiteral("http")) == QStringLiteral("http"));

        const UriComponents outgoing = transformer.transformOutgoing(components);
        CHECK(outgoing.scheme == QStringLiteral("vscode-remote"));
        CHECK(outgoing.authority.value_or(QString()) == QStringLiteral("ssh-remote+box"));

        const UriComponents incoming = transformer.transformIncoming(outgoing);
        CHECK(incoming.scheme == QStringLiteral("file"));

        // URI.revive 形态：$mid 标记 map 的深遍历变换
        QVariantMap payload{{QStringLiteral("$mid"), static_cast<int>(MarshalledId::Uri)},
                            {QStringLiteral("scheme"), QStringLiteral("file")},
                            {QStringLiteral("path"), QStringLiteral("/tmp/a.txt")}};
        const QVariant transformed = transformOutgoingURIs(payload, transformer);
        const QVariantMap transformedMap = transformed.toMap();
        CHECK(transformedMap.value(QStringLiteral("scheme")).toString() == QStringLiteral("vscode-remote"));
        CHECK(transformedMap.value(QStringLiteral("authority")).toString() == QStringLiteral("ssh-remote+box"));

        const QVariant revived = transformAndReviveIncomingURIs(transformed, transformer);
        CHECK(revived.toMap().value(QStringLiteral("$mid")).toInt() == static_cast<int>(MarshalledId::Uri));
        CHECK(revived.toMap().value(QStringLiteral("scheme")).toString() == QStringLiteral("file"));

        // 无 URI 的载荷原样返回
        const QVariant plain = QVariant(QStringLiteral("plain"));
        CHECK(transformIncomingURIs(plain, transformer).toString() == QStringLiteral("plain"));
    }

    TEST_CASE("prefixTree：插入 / 查找 / 删除 / 递归删除与路径变更")
    {
        WellDefinedPrefixTree<QString> tree;
        CHECK(tree.size() == 0);

        tree.insert({QStringLiteral("a"), QStringLiteral("b")}, QStringLiteral("v1"));
        CHECK(tree.size() == 1);
        CHECK(tree.find({QStringLiteral("a"), QStringLiteral("b")}).value_or(QString()) == QStringLiteral("v1"));
        CHECK_FALSE(tree.find({QStringLiteral("a")}).has_value());
        CHECK(tree.hasKeyOrChildren({QStringLiteral("a")}));
        CHECK_FALSE(tree.hasKeyOrParent({QStringLiteral("a")}));
        CHECK(tree.hasKey({QStringLiteral("a"), QStringLiteral("b")}));

        tree.insert({QStringLiteral("a")}, QStringLiteral("v2"));
        CHECK(tree.size() == 2);
        CHECK(tree.hasKeyOrParent({QStringLiteral("a"), QStringLiteral("z")}));
        CHECK(tree.nodes().size() == 1);
        CHECK(tree.entries().at(0).first == QStringLiteral("a"));

        tree.mutate({QStringLiteral("a"), QStringLiteral("b")}, [](const std::optional<QString> &value) {
            return value.value_or(QString()) + QStringLiteral("!");
        });
        CHECK(tree.find({QStringLiteral("a"), QStringLiteral("b")}).value_or(QString()) == QStringLiteral("v1!"));
        CHECK(tree.size() == 2);

        tree.mutatePath({QStringLiteral("a"), QStringLiteral("c")},
                        [](WellDefinedPrefixTree<QString>::Node &node) { node._value = QStringLiteral("v3"); });
        // 基准 prefixTree.ts:56-57 的 mutatePath 传空 fn，opNode:217-220 的 _size 差值为 0，故 size 不变。
        CHECK(tree.size() == 2);

        CHECK(tree.values().size() == 3);

        const std::optional<QString> removed = tree.remove({QStringLiteral("a"), QStringLiteral("c")});
        CHECK(removed.value_or(QString()) == QStringLiteral("v3"));
        // 基准 prefixTree.ts:73 只在命中真实节点时 `this._size--`，故 2 - 1 = 1。
        CHECK(tree.size() == 1);
        CHECK_FALSE(tree.remove({QStringLiteral("a"), QStringLiteral("zzz")}).has_value());

        const std::vector<QString> removedSubtree = tree.deleteRecursive({QStringLiteral("a")});
        CHECK(removedSubtree.size() == 2);
        // 基准 prefixTree.ts:56-57 的 mutatePath 不计 _size，:107-112 的 deleteRecursive 每命中一个值就减一，
        // 故按基准累计是 1 - 2 = -1（_size 与 mutatePath 之间的既有不一致）。
        CHECK(tree.size() == -1);
        // 基准 prefixTree.ts:115-118 仅在 subtree 就是 root 时把 children 置 undefined；此处 subtree 是 a 节点。
        CHECK(tree.root.children.has_value());
        CHECK(tree.root.children->empty());
    }

    TEST_CASE("sseParser：分块解析 / 字段语义 / 事件派发与重连状态")
    {
        std::vector<ISSEEvent> events;
        SSEParser parser([&events](const ISSEEvent &event) { events.push_back(event); });

        parser.feed(QByteArray(": ping\n"
                               "event: greet\n"
                               "id: 7\n"
                               "retry: 1500\n"
                               "data: hello\n"
                               "\n"));
        REQUIRE(events.size() == 1);
        CHECK(events.at(0).type == QStringLiteral("greet"));
        CHECK(events.at(0).data == QStringLiteral("hello"));
        CHECK(events.at(0).id.value_or(QString()) == QStringLiteral("7"));
        CHECK(events.at(0).retry.value_or(0) == 1500);
        CHECK(parser.getLastEventId().value_or(QString()) == QStringLiteral("7"));
        CHECK(parser.getReconnectionTime().value_or(0) == 1500);

        // 无 event 字段默认 message；多行 data 以换行连接
        parser.feed(QByteArray("data: a\ndata: b\n\n"));
        REQUIRE(events.size() == 2);
        CHECK(events.at(1).type == QStringLiteral("message"));
        CHECK(events.at(1).data == QStringLiteral("a\nb"));

        // 跨块行拆分：CRLF 被切成两段时不产生空行事件
        parser.feed(QByteArray("data: part1\r"));
        parser.feed(QByteArray("\ndata: part2\r\n\r\n"));
        REQUIRE(events.size() == 3);
        CHECK(events.at(2).data == QStringLiteral("part1\npart2"));

        // 只有注释/空行不派发事件
        parser.feed(QByteArray(": keep-alive\n\n"));
        CHECK(events.size() == 3);
    }
}

TEST_CASE("network：scheme 常量与匹配、远端资源重写")
{
    using namespace nextpilot::plotscope::base;

    // Schemas 常量与基准字面量一致（含与变量名不同的值）
    CHECK(Schemas::inMemory == QStringLiteral("inmemory"));
    CHECK(Schemas::internal == QStringLiteral("private"));
    CHECK(Schemas::vscodeChatInput == QStringLiteral("chatSessionInput"));
    CHECK(Schemas::sessionsChatInput == QStringLiteral("sessions-chat"));
    CHECK(Schemas::vscodeLocalChatSession == QStringLiteral("vscode-chat-session"));
    CHECK(Schemas::agentHostTerminal == QStringLiteral("agenthost-terminal"));
    CHECK(Schemas::vscodeSourceControl == QStringLiteral("vscode-scm"));
    CHECK(Schemas::commentsInput == QStringLiteral("comment"));
    CHECK(Schemas::vscodeFileResource == QStringLiteral("vscode-file"));

    // matchesScheme：URI 走 scheme 等值，字符串走前缀匹配，均忽略大小写
    const URI remote =
        URI::from(UriComponents{Schemas::vscodeRemote, QStringLiteral("host"), QStringLiteral("/a/b"), {}, {}});
    CHECK(matchesScheme(remote, QStringLiteral("VSCODE-REMOTE")));
    CHECK(matchesScheme(QStringLiteral("FILE:///c:/x"), QStringLiteral("file")));
    CHECK_FALSE(matchesScheme(QStringLiteral("files:///c:/x"), QStringLiteral("file")));
    CHECK(matchesSomeScheme(remote, {QStringLiteral("file"), QStringLiteral("vscode-remote")}));
    CHECK_FALSE(matchesSomeScheme(remote, {QStringLiteral("file"), QStringLiteral("untitled")}));

    // 产品段：quality/commit 缺省回退为 oss/dev
    CHECK(getServerProductSegment(QVariantMap{}) == QStringLiteral("oss-dev"));
    CHECK(getServerProductSegment(QVariantMap{{QStringLiteral("quality"), QStringLiteral("stable")},
                                              {QStringLiteral("commit"), QStringLiteral("abc123")}}) ==
          QStringLiteral("stable-abc123"));

    // rewrite：服务端根路径 + 资源段 + path 查询（连接令牌按 tkn 追加并转义）
    RemoteAuthoritiesImpl authorities;
    authorities.setServerRootPath(QVariantMap{}, QStringLiteral("/vscode"));
    CHECK(authorities.getServerRootPath() == QStringLiteral("/vscode/oss-dev"));
    authorities.set(QStringLiteral("host"), QStringLiteral("127.0.0.1"), 9887);
    authorities.setConnectionToken(QStringLiteral("host"), QStringLiteral("tk n"));
    const URI rewritten = authorities.rewrite(remote);
    CHECK(rewritten.scheme() == Schemas::vscodeRemoteResource);
    CHECK(rewritten.authority() == QStringLiteral("127.0.0.1:9887"));
    CHECK(rewritten.path() == QStringLiteral("/vscode/oss-dev/vscode-remote-resource"));
    CHECK(rewritten.query() == QStringLiteral("path=%2Fa%2Fb&tkn=tk%20n"));

    // IPv6 主机补方括号
    authorities.set(QStringLiteral("v6"), QStringLiteral("::1"), 80);
    CHECK(authorities
              .rewrite(
                  URI::from(UriComponents{Schemas::vscodeRemote, QStringLiteral("v6"), QStringLiteral("/p"), {}, {}}))
              .authority() == QStringLiteral("[::1]:80"));

    // 未登记的 authority 原样输出（基准模板产出 host:port 字面形态）
    CHECK(authorities
              .rewrite(
                  URI::from(UriComponents{Schemas::vscodeRemote, QStringLiteral("none"), QStringLiteral("/p"), {}, {}}))
              .authority() == QStringLiteral(":undefined"));

    // delegate 优先于内建重写
    authorities.setDelegate([](const URI &uri) { return URI(QStringLiteral("mem"), uri.authority(), uri.path()); });
    CHECK(authorities.rewrite(remote).scheme() == QStringLiteral("mem"));
}

TEST_CASE("uriTemplate：解析 / 简单展开 / 保留与否定式展开 / 前缀与转义括号")
{
    using namespace nextpilot::plotscope::base;

    // 字面段与表达式分段保留
    const UriTemplate plain = UriTemplate::parse(QStringLiteral("no-vars"));
    CHECK(plain.components.size() == 1);
    CHECK(plain.resolve(QVariantMap{}) == QStringLiteral("no-vars"));

    // 简单展开：未保留字符按 pctEncode 编码（含 ! ' ( ) *）
    const UriTemplate simple = UriTemplate::parse(QStringLiteral("/s/{var}"));
    // 基准 uriTemplate.ts:47 推入前缀字面段、:84 推入表达式、:86 无条件推入尾段（此处为空串），故为 3 段。
    CHECK(simple.components.size() == 3);
    CHECK(std::get<QString>(simple.components.back()).isEmpty());
    CHECK(simple.resolve(QVariantMap{{QStringLiteral("var"), QStringLiteral("a b!")}}) ==
          QStringLiteral("/s/a%20b%21"));

    // 保留展开（+ 与 #）不编码保留字
    const UriTemplate reserved = UriTemplate::parse(QStringLiteral("{+path}{#frag}"));
    CHECK(reserved.resolve(QVariantMap{{QStringLiteral("path"), QStringLiteral("/a/b")},
                                       {QStringLiteral("frag"), QStringLiteral("x")}}) == QStringLiteral("/a/b#x"));

    // 路径段展开丢弃缺失变量
    const UriTemplate path = UriTemplate::parse(QStringLiteral("/p{/x,y}"));
    CHECK(path.resolve(QVariantMap{{QStringLiteral("x"), QStringLiteral("1")}, {QStringLiteral("y"), QVariant()}}) ==
          QStringLiteral("/p/1"));

    // 查询式展开：名前带 key=，多值用 &
    const UriTemplate form = UriTemplate::parse(QStringLiteral("{?a,b}"));
    CHECK(form.resolve(QVariantMap{{QStringLiteral("a"), QStringLiteral("1")},
                                   {QStringLiteral("b"), QStringLiteral("2")}}) == QStringLiteral("?a=1&b=2"));

    // 参数式（;）空值只留变量名
    const UriTemplate param = UriTemplate::parse(QStringLiteral("{;a,b}"));
    CHECK(param.resolve(QVariantMap{{QStringLiteral("a"), QString()}, {QStringLiteral("b"), QStringLiteral("2")}}) ==
          QStringLiteral(";a;b=2"));

    // 标签式（.）用点连接，缺失值不产生尾随点
    const UriTemplate label = UriTemplate::parse(QStringLiteral("{.x,y}"));
    CHECK(label.resolve(QVariantMap{{QStringLiteral("x"), QStringLiteral("1")}}) == QStringLiteral(".1"));

    // 前缀修饰 :n 按码点截断
    const UriTemplate prefix = UriTemplate::parse(QStringLiteral("{var:3}"));
    CHECK(prefix.resolve(QVariantMap{{QStringLiteral("var"), QStringLiteral("abcdef")}}) == QStringLiteral("abc"));

    // 转义括号按字面量保留
    const UriTemplate escaped = UriTemplate::parse(QStringLiteral("{{literal}}"));
    CHECK(escaped.resolve(QVariantMap{}) == QStringLiteral("{literal}"));

    // 通配展开（*）：数组按标签连接、对象按键值对
    const UriTemplate explodeLabel = UriTemplate::parse(QStringLiteral("{.list*}"));
    CHECK(explodeLabel.resolve(
              QVariantMap{{QStringLiteral("list"), QVariantList{QStringLiteral("a"), QStringLiteral("b")}}}) ==
          QStringLiteral(".a.b"));

    // 变量说明字段解析：explodable / repeatable / optional / prefixLength
    const UriTemplate spec = UriTemplate::parse(QStringLiteral("{a*,b:2,c?}"));
    const auto &comp = std::get<IUriTemplateComponent>(spec.components.at(1));
    CHECK(comp.operator_.isEmpty());
    REQUIRE(comp.variables.size() == 3);
    CHECK(comp.variables.at(0).explodable);
    CHECK(comp.variables.at(0).repeatable);
    CHECK(comp.variables.at(1).prefixLength.value() == 2);
    CHECK_FALSE(comp.variables.at(1).explodable);
    CHECK(comp.variables.at(2).optional);
    CHECK(comp.variables.at(2).name == QStringLiteral("c"));
}

TEST_CASE("jsonSchema：结构承载与递归引用字段")
{
    using namespace nextpilot::plotscope::base;

    // 顶层 schema：type 单值分支、required、properties 键值映射
    IJSONSchema schema;
    schema.id_ = QStringLiteral("https://example/schema.json");
    schema.type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(QStringLiteral("object"));
    schema.required = std::vector<QString>{QStringLiteral("name")};
    auto nameProperty = std::make_shared<IJSONSchema>();
    nameProperty->type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(QStringLiteral("string"));
    nameProperty->description = QStringLiteral("名字");
    schema.properties = IJSONSchemaMap{{QStringLiteral("name"), nameProperty}};

    REQUIRE(schema.properties.has_value());
    REQUIRE(schema.properties->count(QStringLiteral("name")) == 1);
    CHECK(std::get<QString>(*schema.type) == QStringLiteral("object"));

    // 联合字段：additionalProperties 的布尔分支
    schema.additionalProperties = std::variant<bool, std::shared_ptr<IJSONSchema>>(false);
    REQUIRE(schema.additionalProperties.has_value());
    CHECK(std::get<bool>(*schema.additionalProperties) == false);

    // items 的数组分支与 $ref 字段
    IJSONSchema tuple;
    tuple.items = std::variant<std::shared_ptr<IJSONSchema>, std::vector<std::shared_ptr<IJSONSchema>>>(
        std::vector<std::shared_ptr<IJSONSchema>>{nameProperty});
    REQUIRE(std::holds_alternative<std::vector<std::shared_ptr<IJSONSchema>>>(*tuple.items));
    CHECK(std::get<std::vector<std::shared_ptr<IJSONSchema>>>(*tuple.items).size() == 1);
    tuple.ref_ = QStringLiteral("#/$defs/x");
    CHECK(tuple.ref_.value() == QStringLiteral("#/$defs/x"));

    // IJSONSchemaRef 的两个分支
    const IJSONSchemaRef refSchema = nameProperty;
    const IJSONSchemaRef refBool = false;
    CHECK(std::holds_alternative<std::shared_ptr<IJSONSchema>>(refSchema));
    CHECK(std::holds_alternative<bool>(refBool));

    // Equals 收集重复子树
    Equals equals;
    equals.schemas = {nameProperty, nameProperty};
    equals.id = QStringLiteral("_0");
    CHECK(equals.schemas.size() == 2);
}

TEST_CASE("validation：基本类型 / 对象 / 数组 / 元组 / 联合 / 枚举 / 字面量 / 惰性 / $ref")
{
    using namespace nextpilot::plotscope::base;

    // 基本类型：命中与不命中，错误消息带实际 typeof
    CHECK(std::holds_alternative<QVariant>(vString()->validate(QVariant(QStringLiteral("a")))));
    const auto stringError = vString()->validate(QVariant(1));
    REQUIRE(std::holds_alternative<ValidationError>(stringError));
    CHECK(std::get<ValidationError>(stringError).message == QStringLiteral("Expected string, but got number"));
    CHECK(vNumber()->validate(QVariant(1.5)).index() == 0);
    CHECK(vBoolean()->validate(QVariant(true)).index() == 0);
    CHECK(vObjAny()->validate(QVariant(QVariantMap{})).index() == 0);
    CHECK(vObjAny()->validate(QVariant(1)).index() == 1);

    // vUndefined：只接受无效 QVariant
    CHECK(vUndefined()->validate(QVariant()).index() == 0);
    CHECK(vUndefined()->validate(QVariant(QStringLiteral("x"))).index() == 1);

    // 枚举与字面量
    CHECK(std::get<QVariant>(vEnum({QStringLiteral("a"), QStringLiteral("b")})->validate(QVariant(QStringLiteral("b"))))
              .toString() == QStringLiteral("b"));
    const auto enumError = vEnum({QStringLiteral("a")})->validate(QVariant(QStringLiteral("z")));
    REQUIRE(std::holds_alternative<ValidationError>(enumError));
    CHECK(std::get<ValidationError>(enumError).message == QStringLiteral("Expected one of: a"));
    CHECK(std::get<QVariant>(vLiteral(QStringLiteral("lit"))->validate(QVariant(QStringLiteral("lit")))).toString() ==
          QStringLiteral("lit"));
    CHECK(vLiteral(QStringLiteral("lit"))->validate(QVariant(QStringLiteral("other"))).index() == 1);

    // 数组：逐元素校验并保留顺序，错误带下标
    const auto arrayValidator = vArray(vString());
    const auto arrayValue = arrayValidator->validate(QVariant(QVariantList{QStringLiteral("x"), QStringLiteral("y")}));
    REQUIRE(std::holds_alternative<QVariant>(arrayValue));
    CHECK(std::get<QVariant>(arrayValue).toList().size() == 2);
    const auto arrayError = arrayValidator->validate(QVariant(QVariantList{QStringLiteral("x"), QVariant(2)}));
    REQUIRE(std::holds_alternative<ValidationError>(arrayError));
    CHECK(std::get<ValidationError>(arrayError).message ==
          QStringLiteral("Error in element 1: Expected string, but got number"));

    // 元组：长度必须一致
    const auto tupleValidator = vTuple({vString(), vNumber()});
    CHECK(tupleValidator->validate(QVariant(QVariantList{QStringLiteral("a"), 1.0})).index() == 0);
    const auto tupleLengthError = tupleValidator->validate(QVariant(QVariantList{QStringLiteral("a")}));
    REQUIRE(std::holds_alternative<ValidationError>(tupleLengthError));
    CHECK(std::get<ValidationError>(tupleLengthError).message ==
          QStringLiteral("Expected tuple of length 2, but got 1"));

    // 联合：首个命中即返回；oneOf 中过滤 undefined
    const auto unionValidator = vUnion({vNumber(), vString()});
    CHECK(std::get<QVariant>(unionValidator->validate(QVariant(QStringLiteral("s")))).toString() ==
          QStringLiteral("s"));
    CHECK(unionValidator->validate(QVariant(true)).index() == 1);
    const auto unionSchema = vUnion({vString(), vUndefined()})->getJSONSchema();
    REQUIRE(unionSchema.oneOf.has_value());
    CHECK(unionSchema.oneOf->size() == 1);

    // 对象：必填缺失报错、可缺省字段缺省时跳过、schema 的 required 只列必填
    const auto objValidator =
        vObj({{QStringLiteral("name"), vString()}, {QStringLiteral("age"), vOptionalProp(vNumber())}});
    const auto objValue = objValidator->validate(QVariant(QVariantMap{{QStringLiteral("name"), QStringLiteral("n")}}));
    REQUIRE(std::holds_alternative<QVariant>(objValue));
    CHECK(std::get<QVariant>(objValue).toMap().value(QStringLiteral("name")).toString() == QStringLiteral("n"));
    CHECK_FALSE(std::get<QVariant>(objValue).toMap().contains(QStringLiteral("age")));
    const auto objError = objValidator->validate(QVariant(QVariantMap{}));
    REQUIRE(std::holds_alternative<ValidationError>(objError));
    CHECK(std::get<ValidationError>(objError).message ==
          QStringLiteral("Error in property 'name': Expected string, but got undefined"));
    const auto objSchema = objValidator->getJSONSchema();
    REQUIRE(objSchema.required.has_value());
    CHECK(objSchema.required->size() == 1);
    CHECK(objSchema.required->at(0) == QStringLiteral("name"));
    REQUIRE(objSchema.properties.has_value());
    CHECK(objSchema.properties->size() == 2);

    // 惰性：每次校验都重新取 validator
    int calls = 0;
    const auto lazyValidator = vLazy([&calls]() {
        ++calls;
        return vString();
    });
    CHECK(lazyValidator->validate(QVariant(QStringLiteral("v"))).index() == 0);
    CHECK(calls == 1);

    // $ref：校验委托给被包装者，schema 只带 $ref
    const auto refValidator = vWithJsonSchemaRef(QStringLiteral("#/$defs/x"), vString());
    CHECK(refValidator->validate(QVariant(QStringLiteral("v"))).index() == 0);
    CHECK(refValidator->getJSONSchema().ref_.value() == QStringLiteral("#/$defs/x"));

    // validateOrThrow：通过时返回内容，失败时抛出带原消息的异常
    CHECK(objValidator->validateOrThrow(QVariant(QVariantMap{{QStringLiteral("name"), QStringLiteral("n")}}))
              .toMap()
              .value(QStringLiteral("name"))
              .toString() == QStringLiteral("n"));
    CHECK_THROWS_AS(objValidator->validateOrThrow(QVariant(QVariantMap{})), std::runtime_error);
}

TEST_CASE("codicons：库表 / 派生项 / 聚合访问 / 字体字符登记")
{
    using namespace nextpilot::plotscope::base;

    // 库表项与派生项都能按基准键名访问，id 是 kebab-case 形态
    CHECK(Codicon::add.id == QStringLiteral("add"));
    CHECK(Codicon::plus.id == QStringLiteral("plus"));
    CHECK(Codicon::dialogError.id == QStringLiteral("dialog-error"));
    CHECK(Codicon::gitBranchCheckout.id == QStringLiteral("git-branch-checkout"));
    CHECK(codiconsDerived::dialogWarning.id == QStringLiteral("dialog-warning"));

    // Object.values(Codicon)：先库表 764 项、后派生 32 项，顺序与基准一致
    const auto all = getAllCodicons();
    REQUIRE(all.size() == 796);
    CHECK(all.front().id == QStringLiteral("add"));
    CHECK(all.at(763).id == QStringLiteral("trophy"));
    CHECK(all.at(764).id == QStringLiteral("dialog-error"));
    CHECK(all.back().id == QStringLiteral("git-branch-checkout"));

    // 字符串引用形态（register('dialog-error', 'error')）在登记时解析为被引用图标的码点
    const auto &characters = getCodiconFontCharacters();
    REQUIRE(characters.count(QStringLiteral("error")) == 1);
    CHECK(characters.at(QStringLiteral("dialog-error")) == characters.at(QStringLiteral("error")));
    // 数字形态原样登记
    CHECK(characters.at(QStringLiteral("add")) == 0xea60);
    CHECK(characters.at(QStringLiteral("drop-down-button")) == 0xeab4);
}

TEST_CASE("hotReload：开关 / 未启用时空登记 / 启用后登记与注销")
{
    using namespace nextpilot::plotscope::base;

    CHECK_FALSE(isHotReloadEnabled());

    // 未启用时：不登记、返回可 dispose 的空 disposable
    const auto disabled =
        registerHotReloadHandler([](const std::map<QString, QVariant> &, const QString &, const IHotReloadConfig &) {
            return std::optional<AcceptNewExportsHandler>();
        });
    REQUIRE(disabled != nullptr);
    disabled->dispose();

    enableHotReload();
    CHECK(isHotReloadEnabled());

    bool applied = false;
    const auto registration =
        registerHotReloadHandler([&applied](const std::map<QString, QVariant> &oldExports, const QString &newSrc,
                                            const IHotReloadConfig &config) {
            CHECK(oldExports.empty());
            CHECK(newSrc == QStringLiteral("src"));
            CHECK_FALSE(config.mode.has_value());
            return std::optional<AcceptNewExportsHandler>(
                AcceptNewExportsHandler([&applied](const std::map<QString, QVariant> &) {
                    applied = true;
                    return true;
                }));
        });
    REQUIRE(registration != nullptr);
    registration->dispose();

    // symbols：MicrotaskDelay 是“交给 microtask”的同一性标记，同一 TU 内唯一
    CHECK(&MicrotaskDelay == &MicrotaskDelay);
}

TEST_CASE("policy / defaultAccount / desktopEnvironmentInfo / managedSettings")
{
    using namespace nextpilot::plotscope::base;

    // policy：系统策略文件路径、类别显示名表、value 回调承载
    CHECK(LINUX_SYSTEM_POLICY_FILE_PATH == QStringLiteral("/etc/vscode/policy.json"));
    CHECK(PolicyCategoryData().size() == 5);
    CHECK(PolicyCategoryData().at(PolicyCategory::Extensions).key == QStringLiteral("extensionsConfigurationTitle"));
    CHECK(PolicyCategoryData().at(PolicyCategory::IntegratedTerminal).value == QStringLiteral("Integrated Terminal"));
    CHECK(PolicyCategoryData().at(PolicyCategory::InteractiveSession).value == QStringLiteral("Chat"));

    IPolicy policy;
    policy.name = QStringLiteral("chat.mcp");
    policy.category = PolicyCategory::InteractiveSession;
    policy.minimumVersion = QStringLiteral("1.148");
    policy.value = [](const IPolicyData &data) -> QVariant { return QVariant(data.mcp.value_or(false)); };
    CHECK(policy.value(IPolicyData{}).toBool() == false);

    // defaultAccount：可选字段缺省、readonly 结构可整体赋值
    IDefaultAccount account;
    account.authenticationProvider =
        IDefaultAccountAuthenticationProvider{QStringLiteral("github"), QStringLiteral("GitHub"), false};
    account.accountName = QStringLiteral("latercomer");
    account.sessionId = QStringLiteral("session");
    CHECK_FALSE(account.enterprise);
    CHECK_FALSE(account.entitlementsData.has_value());

    IEntitlementsData entitlements;
    entitlements.access_type_sku = QStringLiteral("free");
    entitlements.chat_enabled = true;
    entitlements.organization_login_list = {QStringLiteral("nextpilot")};
    entitlements.quota_snapshots =
        std::map<QString, IQuotaSnapshotData>{{QStringLiteral("chat"), IQuotaSnapshotData{}}};
    CHECK(entitlements.quota_snapshots->at(QStringLiteral("chat")).unlimited == false);
    CHECK_FALSE(entitlements.limited_user_quotas.has_value());

    // desktopEnvironmentInfo：Windows 上没有 XDG_CURRENT_DESKTOP / DESKTOP_SESSION，落到 UNKNOWN
    CHECK(getDesktopEnvironment() == DesktopEnvironment::UNKNOWN);

    // managedSettings：缺省与空数组都返回 undefined
    CHECK_FALSE(extraKnownMarketplacesToConfigDict(std::nullopt).has_value());
    CHECK_FALSE(extraKnownMarketplacesToConfigDict(std::vector<std::variant<QString, IExtraKnownMarketplaceEntry>>{})
                    .has_value());

    // managedSettings：纯字符串项、github 无 override、git + ref + autoUpdate、原型污染键跳过
    std::vector<std::variant<QString, IExtraKnownMarketplaceEntry>> entries;
    entries.emplace_back(QStringLiteral("plain-market"));
    entries.emplace_back(QStringLiteral("__proto__"));
    entries.emplace_back(QStringLiteral("constructor"));
    entries.push_back(IExtraKnownMarketplaceEntry{QStringLiteral("gh"),
                                                  std::nullopt,
                                                  {{QStringLiteral("source"), QStringLiteral("github")},
                                                   {QStringLiteral("repo"), QStringLiteral("microsoft/vscode")}}});
    entries.push_back(IExtraKnownMarketplaceEntry{QStringLiteral("git-ref"),
                                                  true,
                                                  {{QStringLiteral("source"), QStringLiteral("git")},
                                                   {QStringLiteral("url"), QStringLiteral("example.com/x.git")},
                                                   {QStringLiteral("ref"), QStringLiteral("main")}}});
    const auto dict = extraKnownMarketplacesToConfigDict(entries);
    REQUIRE(dict.has_value());
    CHECK(dict->size() == 3);
    CHECK(dict->at(QStringLiteral("plain-market")) == QStringLiteral("plain-market"));
    CHECK(dict->at(QStringLiteral("gh")) == QStringLiteral("microsoft/vscode"));
    INFO(dict->at(QStringLiteral("git-ref")).toStdString());
    CHECK(dict->at(QStringLiteral("git-ref")) ==
          QStringLiteral("{\"source\":\"example.com/x.git#main\",\"autoUpdate\":true}"));
    CHECK(dict->count(QStringLiteral("__proto__")) == 0);
    CHECK(dict->count(QStringLiteral("constructor")) == 0);
}

TEST_CASE("image：MIME 嗅探与像素尺寸")
{
    using namespace nextpilot::plotscope::base;

    // PNG：签名 + IHDR（宽 4、高 3）
    QByteArray png;
    png.append("\x89PNG\r\n\x1a\n", 8);
    png.append(QByteArray(4, '\0'));
    png.append("IHDR", 4);
    png.append("\x00\x00\x00\x04", 4);
    png.append("\x00\x00\x00\x03", 4);
    CHECK(detectImageMimeType(png).value() == QStringLiteral("image/png"));
    const auto pngDimensions = readImageDimensions(VSBuffer::wrap(png));
    REQUIRE(pngDimensions.has_value());
    CHECK(pngDimensions->width == 4);
    CHECK(pngDimensions->height == 3);

    // GIF："GIF89a" + 小端宽高（基准 image.ts:48 要求不少于 12 字节，真实 GIF 头至少 13 字节）
    QByteArray gif;
    gif.append("GIF89a", 6);
    gif.append("\x05\x00\x07\x00", 4);
    gif.append("\x00\x00\x00", 3);
    CHECK(detectImageMimeType(gif).value() == QStringLiteral("image/gif"));
    const auto gifDimensions = readImageDimensions(VSBuffer::wrap(gif));
    REQUIRE(gifDimensions.has_value());
    CHECK(gifDimensions->width == 5);
    CHECK(gifDimensions->height == 7);

    // JPEG：SOF0 段携带帧尺寸
    QByteArray jpeg;
    jpeg.append("\xFF\xD8", 2);                 // SOI
    jpeg.append("\xFF\xE0\x00\x04\x00\x00", 6); // APP0，长度 4（跳过这两个字节后继续）
    jpeg.append("\xFF\xC0\x00\x11\x08", 5);     // SOF0，长度 0x11，精度 8
    jpeg.append("\x00\x10", 2);                 // 高 16
    jpeg.append("\x00\x20", 2);                 // 宽 32
    jpeg.append(QByteArray(8, '\0'));
    CHECK(detectImageMimeType(jpeg).value() == QStringLiteral("image/jpeg"));
    const auto jpegDimensions = readImageDimensions(VSBuffer::wrap(jpeg));
    REQUIRE(jpegDimensions.has_value());
    CHECK(jpegDimensions->width == 32);
    CHECK(jpegDimensions->height == 16);

    // 无法识别的负载
    const QByteArray unknown("not-an-image");
    CHECK_FALSE(detectImageMimeType(unknown).has_value());
    CHECK_FALSE(readImageDimensions(VSBuffer::wrap(unknown)).has_value());
}

TEST_CASE("dataTransfer：字符串项 / 文件项 / 条目表 / MIME 匹配 / UriList")
{
    using namespace nextpilot::plotscope::base;

    const auto stringItem = createStringDataTransferItem(QStringLiteral("hello"));
    CHECK(stringItem.asString() == QStringLiteral("hello"));
    CHECK_FALSE(stringItem.asFile().has_value());
    CHECK(stringItem.value.toString() == QStringLiteral("hello"));

    const auto fileItem =
        createFileDataTransferItem(QStringLiteral("a.txt"), std::nullopt, []() { return QByteArray("ab"); });
    CHECK(fileItem.asString().isEmpty());
    REQUIRE(fileItem.asFile().has_value());
    CHECK(fileItem.asFile()->name == QStringLiteral("a.txt"));
    CHECK_FALSE(fileItem.asFile()->id.isEmpty());
    CHECK(fileItem.asFile()->data() == QByteArray("ab"));

    VSDataTransfer transfer;
    CHECK(transfer.size() == 0);
    transfer.append(QStringLiteral("text/plain"), stringItem);
    CHECK(transfer.has(QStringLiteral("TEXT/PLAIN")));
    CHECK(transfer.size() == 1);
    CHECK(transfer.get(QStringLiteral("text/plain"))->asString() == QStringLiteral("hello"));
    transfer.append(QStringLiteral("image/png"), fileItem);
    CHECK(transfer.size() == 2);
    CHECK(transfer.matches(QStringLiteral("image/*")));
    CHECK(transfer.matches(QStringLiteral("*/*")));
    CHECK(transfer.matches(QStringLiteral("files")));
    CHECK_FALSE(transfer.matches(QStringLiteral("text/html")));
    transfer.replace(QStringLiteral("text/plain"), fileItem);
    CHECK(transfer.get(QStringLiteral("text/plain"))->asString().isEmpty());
    transfer.remove(QStringLiteral("text/plain"));
    CHECK_FALSE(transfer.has(QStringLiteral("text/plain")));

    CHECK(matchesMimeType(QStringLiteral("IMAGE/*"), {QStringLiteral("image/png")}));
    CHECK_FALSE(matchesMimeType(QStringLiteral("text/*"), {QStringLiteral("image/png")}));

    const QString joined =
        UriList::create({QVariant(QStringLiteral("a")), QVariant(QStringLiteral("a")), QVariant(QStringLiteral("b"))});
    CHECK(joined == QStringLiteral("a\r\nb"));
    CHECK(UriList::split(QStringLiteral("a\r\nb")).size() == 2);
    const auto parsed = UriList::parse(QStringLiteral("a\r\n#comment\r\nb"));
    REQUIRE(parsed.size() == 2);
    CHECK(parsed.at(0) == QStringLiteral("a"));
    CHECK(parsed.at(1) == QStringLiteral("b"));
}

TEST_CASE("keybindingLabels：四个标签提供者的修饰键样式与拼装")
{
    using namespace nextpilot::plotscope::base;

    struct TestModifiers final : Modifiers
    {
        bool ctrl = false;
        bool shift = false;
        bool alt = false;
        bool meta = false;
        bool ctrlKey() const override { return ctrl; }
        bool shiftKey() const override { return shift; }
        bool altKey() const override { return alt; }
        bool metaKey() const override { return meta; }
    };

    CHECK(UILabelProvider.modifierLabels.at(OperatingSystem::Windows).ctrlKey == QStringLiteral("Ctrl"));
    CHECK(UILabelProvider.modifierLabels.at(OperatingSystem::Macintosh).metaKey == QStringLiteral("⌘"));
    CHECK(UserSettingsLabelProvider.modifierLabels.at(OperatingSystem::Windows).metaKey == QStringLiteral("win"));
    CHECK(UserSettingsLabelProvider.modifierLabels.at(OperatingSystem::Linux).metaKey == QStringLiteral("meta"));
    // Electron 加速键只给 mac / windows，linux 缺省沿用 windows
    CHECK(ElectronAcceleratorLabelProvider.modifierLabels.at(OperatingSystem::Linux).metaKey ==
          QStringLiteral("Super"));

    const KeyLabelProvider<TestModifiers> keyLabel = [](const TestModifiers &) {
        return std::optional<QString>(QStringLiteral("A"));
    };

    TestModifiers chord;
    chord.ctrl = true;
    chord.shift = true;
    const std::vector<TestModifiers> chords{chord};
    CHECK(UserSettingsLabelProvider.toLabel(OperatingSystem::Windows, chords, keyLabel).value() ==
          QStringLiteral("ctrl+shift+A"));
    CHECK(AriaLabelProvider.toLabel(OperatingSystem::Windows, chords, keyLabel).value() ==
          QStringLiteral("Control+Shift+A"));
    // 空 chords 返回 undefined
    CHECK_FALSE(UserSettingsLabelProvider.toLabel(OperatingSystem::Windows, {}, keyLabel).has_value());
    // 键无法表达时整串返回 undefined
    const KeyLabelProvider<TestModifiers> unknownKey = [](const TestModifiers &) { return std::optional<QString>(); };
    CHECK_FALSE(UserSettingsLabelProvider.toLabel(OperatingSystem::Windows, chords, unknownKey).has_value());
}

TEST_CASE("date：过期时间 / 剩余秒 / 相对时间 / 时长 / 本地 ISO")
{
    using namespace nextpilot::plotscope::base;

    // 过期时间与剩余秒
    CHECK_FALSE(getExpirationTime(std::nullopt).has_value());
    CHECK(getExpirationTime(60, 1000.0).value() == 61000.0);
    CHECK_FALSE(isExpired(std::nullopt));
    CHECK(isExpired(1000.0, 1000.0));
    CHECK_FALSE(isExpired(1001.0, 1000.0));
    CHECK(getRemainingTimeInSeconds(5000.0, 1000.0).value() == 4);
    CHECK(getRemainingTimeInSeconds(5500.0, 1000.0).value() == 5);
    CHECK_FALSE(getRemainingTimeInSeconds(1000.0, 1000.0).has_value());

    // 相对时间：now / 秒 / 分钟（基准文案逐字保留）
    const double now = static_cast<double>(QDateTime::currentMSecsSinceEpoch());
    CHECK(fromNow(now) == QStringLiteral("now"));
    // 基准 date.ts:65-67：未传 disallowNow 且 seconds < 30 时一律返回 now。
    CHECK(fromNow(now - 1000, true) == QStringLiteral("now"));
    CHECK(fromNow(now - 1000, true, false, true) == QStringLiteral("1 sec ago"));
    CHECK(fromNow(now - 2000, true, true, true) == QStringLiteral("2 seconds ago"));
    CHECK(fromNow(now - 3000, false, true, true) == QStringLiteral("3 seconds"));
    CHECK(fromNow(now - 65 * 1000) == QStringLiteral("1 min"));
    CHECK(fromNowByDay(now) == QStringLiteral("Today"));

    // 时长字符串
    CHECK(getDurationString(40) == QStringLiteral("40ms"));
    CHECK(getDurationString(3400) == QStringLiteral("3.4s"));
    CHECK(getDurationString(3400, true) == QStringLiteral("3.4 seconds"));
    CHECK(getDurationString(40, true) == QStringLiteral("40 milliseconds"));

    // 本地 ISO：三位毫秒 + Z 后缀（与基准逐字一致）
    const QDateTime stamp(QDate(2024, 1, 2), QTime(3, 4, 5, 678));
    CHECK(toLocalISOString(stamp) == QStringLiteral("2024-01-02T03:04:05.678Z"));
}

TEST_CASE("extpath：斜杠 / 根 / 合法名 / 行列解析")
{
    using namespace nextpilot::plotscope::foundation;

    CHECK(toSlashes(QStringLiteral("a\\b/c")) == QStringLiteral("a/b/c"));
    CHECK(toPosixPath(QStringLiteral("C:\\x")) == QStringLiteral("/C:/x"));
    CHECK(getRoot(QStringLiteral("/user/far")) == QStringLiteral("/"));
    CHECK(getRoot(QStringLiteral("c:\\files")) == QStringLiteral("c:/"));
    CHECK(getRoot(QStringLiteral("files:///files/path")) == QStringLiteral("files:///"));

    // 基准 extpath.test.ts 按 isWindowsOS 参数分支断言；本仓 Linux 构建 platform::isWindows=false，
    // Windows 语义用例显式传 true（与基准同名参数面一致）。
    CHECK(isValidBasename(QStringLiteral("a.txt")));
    CHECK(isValidBasename(QStringLiteral("a.txt"), true));
    CHECK_FALSE(isValidBasename(QStringLiteral("con"), true)); // Windows 保留名
    CHECK_FALSE(isValidBasename(QStringLiteral("a<b"), true)); // Windows 非法字符
    CHECK_FALSE(isValidBasename(std::nullopt));
    CHECK(isValidBasename(QStringLiteral("con"), false)); // posix 下无保留名约束

    CHECK(hasDriveLetter(QStringLiteral("C:\\x"), true));
    CHECK(getDriveLetter(QStringLiteral("C:\\x"), true).value_or(QString()) == QStringLiteral("C"));
    CHECK_FALSE(getDriveLetter(QStringLiteral("/x"), true).has_value());

    const auto gotoArg = parseLineAndColumnAware(QStringLiteral("C:\\a.txt:12:3"));
    CHECK(gotoArg.path == QStringLiteral("C:\\a.txt"));
    CHECK(gotoArg.line.value() == 12);
    CHECK(gotoArg.column.value() == 3);
    CHECK(parseLineAndColumnAware(QStringLiteral("C:\\a.txt:12")).column.value() == 1);

    // 基准 extpath.ts:227 的分隔符取平台 sep（Windows 是 '\\'），这两个用例显式要 posix 语义。
    CHECK(isEqualOrParent(QStringLiteral("/a/b/c"), QStringLiteral("/a/b"), std::nullopt, true));
    CHECK_FALSE(isEqualOrParent(QStringLiteral("/a/bc"), QStringLiteral("/a/b"), std::nullopt, true));
}

TEST_CASE("scrollable：状态夹紧 / 变更事件 / 立即滚动")
{
    using namespace nextpilot::plotscope::foundation;

    const ScrollState state(false, 100, 500, 450, 50, 400, 380);
    CHECK(state.scrollLeft() == 400);
    CHECK(state.scrollTop() == 350);
    CHECK(state.rawScrollLeft == 450);
    CHECK(state.rawScrollTop == 380);

    const ScrollState moved =
        state.withScrollPosition(INewScrollPosition{std::optional<int>(10), std::optional<int>(20)});
    CHECK(moved.scrollLeft() == 10);
    const ScrollEvent event = moved.createScrollEvent(state, false);
    CHECK(event.scrollLeftChanged);
    CHECK_FALSE(event.widthChanged);
    CHECK(event.oldScrollTop == 350);

    IScrollableOptions options;
    options.forceIntegerValues = false;
    options.smoothScrollDuration = 0;
    options.scheduleAtNextAnimationFrame = [](const std::function<void()> &callback) -> std::unique_ptr<IDisposable> {
        callback();
        return toDisposable([] {});
    };

    Scrollable scrollable(options);
    scrollable.setScrollDimensions(INewScrollDimensions{std::optional<int>(100), std::optional<int>(500),
                                                        std::optional<int>(50), std::optional<int>(400)},
                                   false);

    int fired = 0;
    auto subscription = scrollable.onScroll()([&](const ScrollEvent &e) {
        fired++;
        CHECK(e.scrollTop == 100);
    });
    scrollable.setScrollPositionNow(INewScrollPosition{std::nullopt, std::optional<int>(100)});
    CHECK(fired == 1);
    CHECK(scrollable.getCurrentScrollPosition().scrollTop() == 100);
    subscription->dispose();
}