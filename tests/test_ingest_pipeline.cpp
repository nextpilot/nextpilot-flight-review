// 摄取链回归验收（不依赖产品入口 App/AppContext）：
//   - unbindParser 索引错位：通道与 sink 上下文按下标配对，解绑中间路后
//     扇出仍各写各的数据集（回归时新通道的帧经旧上下文写进别人的数据集）；
//   - 连接对象生命周期：connect/disconnect 全程删除 Connection 本体
//     （非 QObject、无 parent，不 delete 即每次连接泄漏一个），id 可复用。
//
// 解析器用测试自注册的"回显假 parser"：feed 时吐一行 val=实例标记，
// 三个假 parser 标记可区分，据此断言帧落进了正确的数据集。

#include "IngestPipeline.h"
#include "IngestOrchestrator.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "Source.h"
#include "ParserProviders.h"
#include "ps_parser_spi.h"

#include <QCoreApplication>

#include <cstdio>

#include <doctest/doctest.h>

using nextpilot::plotscope::context::IngestOrchestrator;
using nextpilot::plotscope::context::IngestPipeline;
using nextpilot::plotscope::dataengine::Dataset;
using nextpilot::plotscope::dataengine::DatasetTable;
using nextpilot::plotscope::dataengine::ParserBinding;
namespace parserProviders = nextpilot::plotscope::parser::parserProviders;

namespace {

// 回显假 parser：ctx 存实例标记（tag），feed 时吐一行 val=tag。
// 三个 parser 各自 create 返回不同 tag，帧归属即可断言。
struct EchoCtx
{
    int tag;
};

void *echoCreateA() { return new EchoCtx{100}; }
void *echoCreateB() { return new EchoCtx{200}; }
void *echoCreateC() { return new EchoCtx{300}; }
void echoDestroy(void *ctx) { delete static_cast<EchoCtx *>(ctx); }

int32_t echoFeed(void *ctx, const uint8_t *data, uint32_t size, const PsParserSink *sink, PsError *err)
{
    Q_UNUSED(data);
    Q_UNUSED(size);
    Q_UNUSED(err);
    const auto tag = static_cast<EchoCtx *>(ctx)->tag;
    static double value = 0; // 单线程测试；值仅在回调期间存活，宿主立即复制。
    value = tag;
    static const char *kTable = "echo";
    static const char *kColumn = "val";
    static const int64_t kTimeNs = 0;
    PsFrameColumn col{};
    col.name = kColumn;
    col.unit = "";
    col.type = PS_VALUE_F64;
    col.values = &value;
    col.nulls = nullptr;
    PsFrameBatch batch{};
    batch.table = kTable;
    batch.time_ns = &kTimeNs;
    batch.rows = 1;
    batch.columns = 1;
    batch.column_data = &col;
    sink->frame_batch(sink->ctx, &batch);
    return 0; // SPI 契约：0 成功、<0 失败；不是消费字节数。
}

int32_t echoSniff(void *, const uint8_t *, uint32_t) { return 0; }
int32_t echoFinish(void *, const PsParserSink *, PsError *) { return 0; }
void echoReset(void *) {}

PsParserVtable echoVtable(void *(*create)())
{
    PsParserVtable vt{};
    vt.abi_version = PS_PARSER_ABI_VERSION;
    vt.struct_size = sizeof(PsParserVtable);
    vt.create = create;
    vt.destroy = echoDestroy;
    vt.sniff = echoSniff;
    vt.feed = echoFeed;
    vt.finish = echoFinish;
    vt.reset = echoReset;
    return vt;
}

PsParserInfo echoInfo(const char *id)
{
    PsParserInfo info{};
    info.abi_version = PS_PARSER_ABI_VERSION;
    info.id = id;
    info.display_name = id;
    info.extensions = "";
    info.can_sniff = 0;
    info.streaming = 1;
    return info;
}

// 三个假 parser 的注册（每个 create 返回带独立 tag 的实例）。
// 进程级单例：注册表全局唯一，同名重复注册会被拒；vtable 引用的宿主对象
// 也必须活得比所有用例久（首个用例的栈对象析构后不能留下悬垂 entry）。
struct FakeParsers
{
    PsParserVtable a = echoVtable(echoCreateA);
    PsParserVtable b = echoVtable(echoCreateB);
    PsParserVtable c = echoVtable(echoCreateC);

    FakeParsers()
    {
        const auto ia = echoInfo("fake-a");
        const auto ib = echoInfo("fake-b");
        const auto ic = echoInfo("fake-c");
        REQUIRE(parserProviders::registerParser(ia, &a, QStringLiteral("test")));
        REQUIRE(parserProviders::registerParser(ib, &b, QStringLiteral("test")));
        REQUIRE(parserProviders::registerParser(ic, &c, QStringLiteral("test")));
    }
};

FakeParsers &fakeParsers()
{
    static FakeParsers inst;
    return inst;
}

// 读某数据集 echo 表的 val 值（无表/无行返回 -1）。
double readEchoValue(const DatasetTable &repo, int datasetId)
{
    const Dataset *ds = repo.get(datasetId);
    if (!ds)
        return -1;
    const auto view = ds->channel(QStringLiteral("echo"), QStringLiteral("val"));
    if (!view || view->value.isEmpty())
        return -1;
    return view->value.first();
}

// 某数据集 echo 表的行数（无表返回 -1）。
int echoRows(const DatasetTable &repo, int datasetId)
{
    const Dataset *ds = repo.get(datasetId);
    if (!ds)
        return -1;
    const nextpilot::plotscope::dataengine::Table *t = ds->table(QStringLiteral("echo"));
    return t ? t->rows : -1;
}

} // namespace

TEST_CASE("ingest: unbindParser 后扇出配对不错位（回归）")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv); // QUdpSocket/延迟删除需要 QCoreApplication 在场。

    FakeParsers &fakes = fakeParsers();
    Q_UNUSED(fakes);
    DatasetTable repo;
    IngestPipeline pipeline(repo);

    const ParserBinding bindA{QStringLiteral("fake-a"), QString(), true, QByteArray()};
    const ParserBinding bindB{QStringLiteral("fake-b"), QString(), true, QByteArray()};
    const ParserBinding bindC{QStringLiteral("fake-c"), QString(), true, QByteArray()};
    const auto r1 = pipeline.bindParser(1, bindA, 901);
    const auto r2 = pipeline.bindParser(1, bindB, 902);
    const auto r3 = pipeline.bindParser(1, bindC, 903);
    REQUIRE(r1);
    REQUIRE(r2);
    REQUIRE(r3);
    CHECK(pipeline.channelCount(1) == 3);
    CHECK(pipeline.channels(1).size() == 3); // 与 channelCount 同源：两路查询必须一致。

    // 基线轮：三路各落一行（顺带验证落库路径本身可用）。
    const uint8_t payload[] = {'x'};
    CHECK(pipeline.feed(1, payload, 1) == 1);
    pipeline.finish(1);
    CHECK(echoRows(repo, 901) == 1);
    CHECK(echoRows(repo, 902) == 1);
    CHECK(echoRows(repo, 903) == 1);
    CHECK(readEchoValue(repo, 901) == doctest::Approx(100.0));
    CHECK(readEchoValue(repo, 902) == doctest::Approx(200.0));
    CHECK(readEchoValue(repo, 903) == doctest::Approx(300.0));

    // 解绑中间路 fake-b：通道与 sink 上下文必须同步前移。
    REQUIRE(pipeline.unbindParser(1, QStringLiteral("fake-b")));
    CHECK(pipeline.channelCount(1) == 2);

    // 回归轮：A/C 各再落一行；B 的数据集不得再收帧
    // （索引错位回归时，C 的帧会经 B 的旧上下文落进 902）。
    CHECK(pipeline.feed(1, payload, 1) == 1);
    pipeline.finish(1);
    CHECK(echoRows(repo, 901) == 2);
    CHECK(echoRows(repo, 903) == 2);
    CHECK(echoRows(repo, 902) == 1);
    CHECK(readEchoValue(repo, 901) == doctest::Approx(100.0));
    CHECK(readEchoValue(repo, 903) == doctest::Approx(300.0));
    CHECK(pipeline.channelError(1, QStringLiteral("fake-a")).isEmpty());
    CHECK(pipeline.channelError(1, QStringLiteral("fake-c")).isEmpty());
}

TEST_CASE("ingest: 连接对象随 disconnect 释放且 sourceId 可复用（回归）")
{
    FakeParsers &fakes = fakeParsers();
    Q_UNUSED(fakes);
    DatasetTable repo;
    IngestPipeline pipeline(repo);
    IngestOrchestrator orchestrator(repo, pipeline, nullptr);

    // 端口 0 = 系统分配，避免测试间冲突；泄漏的 Connection 在 sanitizers CI 下会爆。
    for (int round = 0; round < 20; ++round)
    {
        QString err;
        const int id = orchestrator.connectUdp(QStringLiteral("127.0.0.1"), 0, QStringList{QStringLiteral("fake-a")},
                                               QString(), &err);
        REQUIRE(id >= 0);
        REQUIRE(orchestrator.connection(id) != nullptr);
        CHECK(orchestrator.connection(id)->parsers == QStringList{QStringLiteral("fake-a")});

        REQUIRE(orchestrator.disconnect(id));
        CHECK(orchestrator.connection(id) == nullptr);
        CHECK(!orchestrator.disconnect(id)); // 重复断开：明确失败，无二次释放。
    }

    // 复用无残留：最后一轮 connect 后 connection() 的端点信息是本轮的。
    QString err;
    const int id =
        orchestrator.connectUdp(QStringLiteral("127.0.0.1"), 0, QStringList{QStringLiteral("fake-c")}, QString(), &err);
    REQUIRE(id >= 0);
    REQUIRE(orchestrator.connection(id) != nullptr);
    CHECK(orchestrator.connection(id)->parsers == QStringList{QStringLiteral("fake-c")});
    REQUIRE(orchestrator.disconnect(id));
}
