#include "App.h"
#include "test_registry_access.h"
#include "Intent.h"
#include "WorkspaceDataConfig.h"
#include "DatasetRegistry.h"
#include "Dataset.h"
#include "ExtensionRegistry.h"
#include "PluginScanner.h"
#include "Toolbox.h"
#include "Contribution.h"
#include "Registry.h"
#include "NullContributionSink.h"
#include "ServiceLocator.h"
#include "IWorkbenchContribution.h"
#include "ICommands.h"
#include "InstantiationService.h"
#include "CommandAdapter.h"
#include "DecodedFrame.h"
#include "IMessageParser.h"
#include "NmeaMessageParser.h"
#include "DataModule.h"
#include "IReportExportHost.h"

#include <QCoreApplication>
#include <QSet>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QJsonDocument>
#include <QTemporaryDir>

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
// IKYDH2 测试替身：report.export 的安装/卸载由模块生命周期驱动，不依赖 Qt Widgets。
class FakeReportExportHost final : public nextpilot::plotscope::report::IReportExportHost
{
public:
    explicit FakeReportExportHost(nextpilot::plotscope::context::AppContext &ctx) : m_ctx(ctx) {}

    void install() override
    {
        if (m_installed)
            return;
        m_ctx.interactions().registerViewAction(
            QStringLiteral("report.export"),
            [](const QVariantMap &) -> nextpilot::plotscope::foundation::Result<QVariant> {
                return nextpilot::plotscope::foundation::Result<QVariant>(QVariant(QStringLiteral("ok")));
            });
        m_installed = true;
    }

    void uninstall() override
    {
        if (!m_installed)
            return;
        m_ctx.interactions().unregisterViewAction(QStringLiteral("report.export"));
        m_installed = false;
    }

    bool installed() const { return m_installed; }

private:
    nextpilot::plotscope::context::AppContext &m_ctx;
    bool m_installed = false;
};
} // namespace

// Release(NDEBUG) 下 assert 是空操作；用 CHECK 做真实断言，避免有副作用的
// 调用被 assert 包裹后在 Release 里整个消失（历史踩过坑）。
#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                            \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

using namespace nextpilot::plotscope::app;
using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::dataset;
using namespace nextpilot::plotscope::intent;
using namespace nextpilot::plotscope::uischema;
using namespace nextpilot::plotscope::registry;
using namespace nextpilot::plotscope::parser;
namespace parser = nextpilot::plotscope::parser; // 限定名 parser:: 需别名
using namespace nextpilot::plotscope::context;

// ============================================================================
// 「新增一个 module / extension 不修改其他代码」的证明
//
// 下面这两个假模块与假包**只在本测试文件里**定义并静态自注册。
// 它们的加入没有改动宿主、App、注册表或任何既有模块/扩展的一行代码——
// 这正是自注册机制要兑现的承诺：如果哪天必须去改 App.cpp 才能加一个模块，
// 这条测试就会失败，提醒我们机制退化了。
// ============================================================================

namespace {

// 探针模块的意图处理器。普通类即可（不需要 Q_OBJECT：它不发信号）。
class ProbeHandler final : public IIntentHandler
{
public:
    bool canHandle(const Intent &intent) const override { return intent.op == QStringLiteral("probe.ping"); }
    Result<IntentResult> execute(const Intent &) override
    {
        IntentResult r;
        r.payload = QStringLiteral("pong");
        return r;
    }
};

// 假模块：声明一个能力，提供一个意图处理器。
class ProbeModule final : public nextpilot::plotscope::host::IWorkbenchContribution
{
    Q_OBJECT
public:
    static nextpilot::plotscope::registry::ExtensionDescription extensionDescription()
    {
        nextpilot::plotscope::registry::ExtensionDescription d;
        d.identifier = QStringLiteral("mod.probe");
        d.name = QStringLiteral("探针模块");
        d.version = QStringLiteral("1.0");
        d.isBuiltin = true;
        d.activationEvents = {QStringLiteral("*")};
        return d;
    }
    static nextpilot::plotscope::host::IWorkbenchContribution *create() { return new ProbeModule(); }

    nextpilot::plotscope::registry::ExtensionDescription description() const override { return extensionDescription(); }

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override
    {
        auto *cmds = services.getService<nextpilot::plotscope::workbench::ICommands>(QStringLiteral("vscode.commands"));
        if (cmds)
            cmds->registerCommand(QStringLiteral("probe.ping"), nextpilot::plotscope::workbench::asCommandHandler(
                                                                    new ProbeHandler, QStringLiteral("probe.ping")));
    }
};

// 假扩展包：带一个 UI 动作。包只是 build() 工厂——填一份纯数据清单，
// 静态自注册机制只要求提供 packId() 与 build() 两个静态接口。
struct ProbePack
{
    static QString packId() { return QStringLiteral("pack.probe"); }
    static std::unique_ptr<Pack> build()
    {
        auto pack = std::make_unique<Pack>();
        pack->id = packId();
        pack->name = QStringLiteral("探针工具箱");
        pack->uiActions.append({{QStringLiteral("probe.ui.act"), QStringLiteral("探针动作"),
                                 QStringLiteral("ribbon.group.plot.series"), QString(), QString()}});
        return pack;
    }
};

} // namespace

// 静态自注册：与生产代码里的模块/包完全同一套机制。
PS_REGISTER_EXTENSION(::ProbeModule)
PS_REGISTER_PACK(::ProbePack)

static QString writeCsv(const QTemporaryDir &dir)
{
    const QString path = dir.filePath(QStringLiteral("demo.csv"));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return {};
    QTextStream out(&f);
    out << "time,roll,pitch\n"
        << "0,1.0,2.0\n"
        << "1,1.5,2.5\n"
        << "2,2.0,3.0\n";
    f.close();
    return path;
}

// ---- 合成 ULog v1 测试样本 ------------------------------------------------
// 复用旧 extension 的协议知识手工构造：一个 F 格式定义 + A 订阅 + N 条 D 数据，
// 外加 L 事件段。timestamp 为 U64 微秒，字段 float x / uint16 y（验证 typed 列）。
static void put16(QByteArray &b, quint16 v)
{
    b.append(static_cast<char>(v & 0xff));
    b.append(static_cast<char>((v >> 8) & 0xff));
}
static void put32(QByteArray &b, quint32 v)
{
    for (int i = 0; i < 4; ++i)
        b.append(static_cast<char>((v >> (8 * i)) & 0xff));
}
static void put64(QByteArray &b, quint64 v)
{
    for (int i = 0; i < 8; ++i)
        b.append(static_cast<char>((v >> (8 * i)) & 0xff));
}
static void putFloat(QByteArray &b, float v)
{
    quint32 bits = 0;
    std::memcpy(&bits, &v, 4);
    put32(b, bits);
}

static void addUlogMessage(QByteArray &out, char type, const QByteArray &body)
{
    put16(out, static_cast<quint16>(body.size()));
    out.append(type);
    out.append(body);
}

// 生成 rows 行、每 topic 两列（F32 x / U16 y）的 ULog；覆盖 kChunkRows=4096 的分批。
static QString writeUlog(const QTemporaryDir &dir, int rows, qint64 *firstUs, qint64 *lastUs)
{
    const QByteArray f("sensor:uint64_t timestamp;float x;uint16_t y;");
    const QString path = dir.filePath(QStringLiteral("demo.ulg"));
    QByteArray out;
    // 头：magic(7) + version(1) + start_timestamp(8)
    out.append("ULog", 4);
    out.append(static_cast<char>(0x01));
    out.append(static_cast<char>(0x12));
    out.append(static_cast<char>(0x35));
    out.append(static_cast<char>(0x01)); // version v1
    put64(out, 0);                       // start timestamp

    addUlogMessage(out, 'F', f);
    QByteArray a;
    a.append(static_cast<char>(0)); // multiId
    put16(a, 1);                    // msgId
    a.append("sensor", 6);
    a.append(static_cast<char>(0)); // cstring terminator
    addUlogMessage(out, 'A', a);

    *firstUs = 1000000; // 起始 1.0s
    for (int i = 0; i < rows; ++i)
    {
        const quint64 ts = static_cast<quint64>(*firstUs) + static_cast<quint64>(i) * 1000ULL; // 每行 1ms
        QByteArray d;
        put16(d, 1);                               // msgId
        put64(d, ts);                              // timestamp U64 微秒
        putFloat(d, static_cast<float>(i) * 0.5f); // x = i*0.5
        put16(d, static_cast<quint16>(i % 1000));  // y
        addUlogMessage(out, 'D', d);
        *lastUs = static_cast<qint64>(ts);
    }
    // L 事件段：level=6, timestamp=1.5s, "armed"
    QByteArray l;
    l.append(static_cast<char>(6));
    put64(l, 1500000);
    l.append("armed", 5);
    addUlogMessage(out, 'L', l);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(out);
    file.close();
    return path;
}

static Intent loadIntent(const QString &path)
{
    Intent i;
    i.op = QStringLiteral("data.load");
    i.params[QStringLiteral("path")] = path;
    i.params[QStringLiteral("format")] = QStringLiteral("csv");
    return i;
}

static Intent renderIntent(DatasetId id, const QString &channel)
{
    Intent i;
    i.op = QStringLiteral("plot.render");
    i.params[QStringLiteral("dataset")] = id;
    if (!channel.isEmpty())
        i.params[QStringLiteral("channel")] = channel;
    return i;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    const QString csv = writeCsv(dir);

    // 1) 模块与工具箱分离装载：
    //    - 模块模块含内置 3 个（data/plot/script）+ 本文件自注册的探针模块；
    //    - 格式不再是模块，而是工具箱里的驱动；
    //    - 外部插件扫描入口存在（本轮无插件，报告为空但接口可用）。
    //
    // 注意"探针"这两项：它们只在本测试文件里定义并自注册，宿主/App/注册表
    // 以及所有既有模块与扩展的代码一行未改。它们能被装载，正是
    // 「新增 module / extension 不修改其他代码」的直接证明。
    App application;
    FakeReportExportHost fakeReportHost(application.context());
    application.services().registerSingleton(
        QStringLiteral("report.exportHost"), &fakeReportHost, QStringLiteral("test"), 1,
        nextpilot::plotscope::instantiation::ServiceTypeTag<nextpilot::plotscope::report::IReportExportHost>::value());
    const auto errors = application.startup(true);
    CHECK(errors.isEmpty());
    CHECK(application.extensions().getActivatedExtensions().size() ==
          9); // 8 内置（含 mod.report / mod.workspace）+ 1 探针
    CHECK(application.extensions().isActivated(QStringLiteral("mod.probe")));
    // 内置模块：数据/绘图/脚本/设置 + 本轮补齐的协议/分析/报告。
    CHECK(application.extensions().isActivated(QStringLiteral("mod.settings")));
    CHECK(application.extensions().isActivated(QStringLiteral("mod.protocol")));
    CHECK(application.extensions().isActivated(QStringLiteral("mod.analysis")));
    CHECK(application.extensions().isActivated(QStringLiteral("mod.report")));
    CHECK(application.extensions().isActivated(QStringLiteral("mod.workspace")));

    // IKYDH2：卸载 mod.report 摘除 report.export（替换 host 实现，与 GUI 同路径）。
    {
        const int actionsBefore = application.context().interactions().count();
        CHECK(application.context().interactions().keysAsStrings().contains(QStringLiteral("report.export")));
        CHECK(application.extensions().deactivateExtension(QStringLiteral("mod.report")));
        CHECK(!application.context().interactions().keysAsStrings().contains(QStringLiteral("report.export")));
        CHECK(application.extensions().activateByEvent(QStringLiteral("onStartupFinished"), QStringList()).isEmpty());
        CHECK(application.context().interactions().keysAsStrings().contains(QStringLiteral("report.export")));
        CHECK(application.context().interactions().count() == actionsBefore);
        CHECK(application.extensions().activateByEvent(QStringLiteral("onStartupFinished"), QStringList()).isEmpty());
        CHECK(application.context().interactions().count() == actionsBefore);
        CHECK(fakeReportHost.installed());
        fprintf(stdout, "[ok] 卸载并重激活 report 模块后 report.export 恢复，且不叠加\n");
    }

    // 探针模块提供的能力可用（它自带的意图处理器已被注册）。
    {
        Intent ping;
        ping.op = QStringLiteral("probe.ping");
        const auto pong = application.commands().execute(ping);
        CHECK(pong);
        CHECK(pong.value().payload.toString() == QStringLiteral("pong"));
    }
    fprintf(stdout, "[ok] 零改动新增：测试内自注册的探针模块被自动装载并可执行\n");

    // 协议模块的意图面已真正接进宿主分发——不是"模块里有个能跑的静态类"。
    // 走 host.execute 才证明脚本/CLI 拿到的就是这份实现。
    {
        Intent v;
        v.op = QStringLiteral("protocol.validate");
        v.params.insert(QStringLiteral("template"),
                        QStringLiteral(R"({"name":"arch_tpl","mode":"bin","layout":"sequential",
                            "segments":[{"name":"a","type":"u8"}]})"));
        const auto r = application.commands().execute(v);
        CHECK(r.ok());
        CHECK(r.value().payload.toMap().value(QStringLiteral("ok")).toBool());

        // 非法模板经同一路径必须带回结构化原因，而不是空错误。
        Intent bad = v;
        bad.params.insert(QStringLiteral("template"),
                          QStringLiteral(R"({"name":"x","segments":[{"name":"a","type":"u8"}]})"));
        const auto rb = application.commands().execute(bad);
        CHECK(rb.ok()); // 意图本身成功执行
        CHECK(!rb.value().payload.toMap().value(QStringLiteral("ok")).toBool());
        CHECK(!rb.value().payload.toMap().value(QStringLiteral("issues")).toStringList().isEmpty());
    }
    fprintf(stdout, "[ok] 协议模块意图接入宿主分发：protocol.validate 经 host.execute 可执行\n");

    ExtensionRegistry &toolbox = (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
        application.context().registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)));
    // 断言语义（关键格式已装入）而非硬编码总数——加一个格式驱动不该让契约测试变红。
    CHECK(toolbox.drivers().size() >= 3);
    CHECK(toolbox.contains(QStringLiteral("csv")));
    CHECK(toolbox.contains(QStringLiteral("ulog")));
    CHECK(toolbox.contains(QStringLiteral("custom-protocol"))); // 自定义协议格式
    // 探针包也自动进了工具箱（同样零改动）。
    CHECK(toolbox.packs.contains(QStringLiteral("pack.probe")));
    fprintf(stdout, "[ok] 零改动新增：测试内自注册的探针扩展包被自动装入工具箱\n");
    // 两种发现路径：按 format 精确查找 + 按文件后缀推断。
    CHECK(toolbox.driverForFormat(QStringLiteral("csv")) != nullptr);
    CHECK(toolbox.driverForFormat(QStringLiteral("ulog")) != nullptr);
    CHECK(toolbox.driverForPath(QStringLiteral("x.ULG"))->id() == QStringLiteral("ulog"));
    CHECK(toolbox.driverForPath(QStringLiteral("x.csv"))->id() == QStringLiteral("csv"));

    // 工具箱按业务领域分类：CSV=通用，ULog=飞控。
    CHECK(toolbox.driverForFormat(QStringLiteral("csv"))->domain() == Domain::General);
    CHECK(toolbox.driverForFormat(QStringLiteral("ulog"))->domain() == Domain::Autopilot);
    CHECK(toolbox.driverForFormat(QStringLiteral("custom-protocol"))->domain() == Domain::General);
    CHECK(toolbox.driversByDomain(Domain::General).size() >= 2); // CSV + 自定义协议
    fprintf(stdout, "[arch] packs=%d drivers=%d parsers=%d domains=%lld auto=%lld ap=%lld gen=%lld\n",
            (int)toolbox.packs.count(), (int)toolbox.drivers().size(), (int)toolbox.parsers().size(),
            (long long)toolbox.domains().size(), (long long)toolbox.driversByDomain(Domain::Automotive).size(),
            (long long)toolbox.driversByDomain(Domain::Autopilot).size(),
            (long long)toolbox.driversByDomain(Domain::General).size());
    CHECK(toolbox.driversByDomain(Domain::Autopilot).size() == 2);
    // Automotive 不再是空领域：T6.1 的 MDF 扩展把 mdf4 挂在汽车域下。
    CHECK(toolbox.driversByDomain(Domain::Automotive).size() == 2);
    CHECK(toolbox.driverForFormat(QStringLiteral("mdf4")) != nullptr);
    if (toolbox.driverForFormat(QStringLiteral("mdf4")))
        CHECK(toolbox.driverForFormat(QStringLiteral("mdf4"))->domain() == Domain::Automotive);
    CHECK(toolbox.driverForPath(QStringLiteral("x.mf4")) != nullptr);
    if (toolbox.driverForPath(QStringLiteral("x.mf4")))
        CHECK(toolbox.driverForPath(QStringLiteral("x.mf4"))->id() == QStringLiteral("mdf4"));
    CHECK(toolbox.domains().size() == 4); // 通用/飞控/汽车/机器人
    CHECK(QString::fromLatin1(domainKey(Domain::Gnss)) == QStringLiteral("gnss"));
    CHECK(domainName(Domain::Robotics) == QStringLiteral("机器人"));

    // 外部插件扫描（本轮预留入口）：空目录返回空报告，不报错、不影响内置格式。
    const int formatsBeforeScan = toolbox.drivers().size();
    nextpilot::plotscope::ext::PluginScanReport scan =
        nextpilot::plotscope::ext::scanExternalPlugins(toolbox, dir.path());
    CHECK(scan.discovered.isEmpty());
    CHECK(toolbox.drivers().size() == formatsBeforeScan); // 扫描未改动工具箱
    fprintf(stdout, "[ok] 模块(3) 与工具箱(%d 格式驱动) 分离装载；自注册 + 后缀推断 + 插件扫描入口就绪\n",
            formatsBeforeScan);

    // 1b) 工具箱是开放贡献点系统：扩展包装载/卸载 + 六类贡献 + (kind,domain) 二维索引。
    {
        // 五个业务方向各一个扩展包 + MDF+ 本文件自注册的探针包；
        // 包是装载/卸载的原子单位。包本身就是一条数据（packs 表），查询零特殊 API。
        CHECK(toolbox.packs.count() == 10); // 5 业务包 + mdf + rosbag2 + blf + apbin + 本测试探针包
        CHECK(toolbox.packs.find(QStringLiteral("pack.common")) != nullptr);
        CHECK(toolbox.packs.find(QStringLiteral("pack.autopilot")) != nullptr);
        CHECK(toolbox.packs.find(QStringLiteral("pack.automotive")) != nullptr);
        CHECK(toolbox.packs.find(QStringLiteral("pack.mdf")) != nullptr);
        CHECK(toolbox.packs.find(QStringLiteral("pack.robotics")) != nullptr);
        CHECK(toolbox.packs.find(QStringLiteral("pack.gnss")) != nullptr);
        const PackInfo *ap = toolbox.packs.find(QStringLiteral("pack.autopilot"));
        CHECK(ap != nullptr && ap->domain == Domain::Autopilot);

        // 内容全是数据，每种一张 Registry<T>：按类型读表，无 kind 字符串、无转型。
        // （计数含本测试文件自注册的探针包贡献：+1 个 UI 动作；条目数而非贡献对象数）
        CHECK(toolbox.drivers().size() == 7); // csv + ulog + custom-protocol + mdf4 + rosbag2 + blf + apbin

        // 来源画廊条目严格派生自 toolbox 驱动元数据（DataModule::sourceGalleryActions），
        // 不是工作台里的格式常量表：驱动增减 → 条目随之增减；id/label/visual 逐一对应驱动。
        {
            const QList<parser::IMessageParser *> drv = toolbox.drivers();
            const QList<UiAction> gallery = DataModule::sourceGalleryActions(drv);
            const int common = qMin(4, int(drv.size()));
            CHECK(gallery.size() == drv.size() + common);

            QSet<QString> fmtIds;
            for (int i = 0; i < drv.size(); ++i)
            {
                parser::IMessageParser *d = drv.at(i);
                const QString fmtId = QStringLiteral("data.source.") + d->id();
                const UiAction *fmt = nullptr;
                const UiAction *fav = nullptr;
                for (const UiAction &a : gallery)
                {
                    if (a.id == fmtId)
                        fmt = &a;
                    else if (a.id == QStringLiteral("data.source.common.") + d->id())
                        fav = &a;
                }
                CHECK(fmt != nullptr);
                if (fmt)
                {
                    CHECK(fmt->label == d->displayName());
                    CHECK(fmt->icon == QStringLiteral("plot/") + d->id()); // A2c：visual 并入 icon
                    CHECK(fmt->slotId == QStringLiteral("ribbon.group.data.sources"));
                    CHECK(fmt->galleryGroup == QStringLiteral("文件格式"));
                    CHECK(fmt->intentOp == QStringLiteral("data.load"));
                    fmtIds.insert(fmtId);
                }
                // 常用组只收前四个驱动；其余驱动不应有 common 条目。
                CHECK(fav != nullptr == (i < 4));
            }
            CHECK(fmtIds.size() == drv.size());

            // 裁掉一个驱动：派生集合同步收缩，证明条目数跟随元数据而非常量表。
            const QList<parser::IMessageParser *> fewer = drv.mid(0, drv.size() - 1);
            const QList<UiAction> fewerGallery = DataModule::sourceGalleryActions(fewer);
            CHECK(fewerGallery.size() == fewer.size() + qMin(4, int(fewer.size())));
        }
        // c7 后登记表为 3 条：D13 删掉 Menu/DockPanel/Canvas 三种死槽，挂在死槽上的 3 条随之退役——
        // 飞控 ap.dock.tuning（调参面板，原 dock.left）、ap.canvas.trajectory（航迹工具，原 canvas.tool）、
        // 汽车 car.dock.can（CAN 报文面板，原 dock.right），均"待对应视图落地后回归"。
        // 仍在表的：ap.plot.attitude（改挂 ribbon.group.plot.series）、rob.plot.tf、probe.ui.act。
        CHECK(toolbox.uiActions.count() == 3); // 飞控1 + 机器人1 + 探针1（死槽退役 3 条）
        // A2d 第②步：旧包面板声明面（Pack.panels）退场——面板清单计数断言
        // 随通道删除迁移到 GUI 面（test_gui 3b：automotive.canBrowser 经 IViewsService）。
        CHECK(toolbox.scripts.count() == 2);
        CHECK(toolbox.dataAssets.count() == 1);
        CHECK(toolbox.examples.count() == 1);
        CHECK(toolbox.docs.count() == 5);
        // 解析器（4 格式 + NMEA）走行为通道，按 outputs() 区分能力。
        CHECK(toolbox.parsers().size() == 8); // 4 数值格式 + NMEA + rosbag2 + blf + apbin

        // 归属是字段：provider/domain 由 mount() 自动写入（按包原子装卸的依据）。
        for (const UiAction &a : toolbox.uiActions.values())
        {
            if (a.id.startsWith(QStringLiteral("ap.")))
            {
                CHECK(a.provider == QStringLiteral("pack.autopilot"));
                CHECK(a.domain == Domain::Autopilot);
            }
        }
        // 按领域过滤 = 对表条目按 domain 字段过滤。
        int apUi = 0, generalDocs = 0;
        for (const UiAction &a : toolbox.uiActions.values())
            if (a.domain == Domain::Autopilot)
                ++apUi;
        // 同上：飞控包只剩 ap.plot.attitude 一条在登记表里（另 2 条已随死槽退役）。
        CHECK(apUi == 1);
        for (const DocEntry &d : toolbox.docs.values())
            if (d.domain == Domain::General)
                ++generalDocs;
        CHECK(generalDocs == 1);

        // 飞控包的 UI/文档条目（纯数据，headless 也成立）。
        const UiAction *attitude = toolbox.uiActions.find(QStringLiteral("ap.plot.attitude"));
        CHECK(attitude != nullptr && attitude->intentOp == QStringLiteral("plot.render"));
        const DocEntry *ulogDoc = toolbox.docs.find(QStringLiteral("ap.doc.ulog"));
        CHECK(ulogDoc != nullptr);

        // A2d 第②步：旧包面板声明面（Pack.panels）退场——汽车面板描述的
        // headless 断言随通道删除迁移到 GUI 面（test_gui 3b/3c：IViewsService 读回
        // automotive.canBrowser，owner == "automotive"）。

        // Ribbon 页/组：工作台级 3 页由 host::shellContributes() 声明，业务 6 页由各模块
        // contributes 声明——都落同一张 contributes 数据面（VSCode 扩展点口径）。
        const auto *ext = static_cast<const nextpilot::plotscope::registry::ExtensionRegistry *>(
            application.context().registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension));
        CHECK(ext != nullptr);
        if (ext)
        {
            const auto pages = ext->ribbonPages();
            // 模块已统一按内部扩展处理（2026-11-28 裁决）：激活即应用 contributes，
            // headless 下 9 个页全部在——工作台级 3（开始/文件/视图）+ 业务 6（数据/绘图/
            // 脚本/协议/分析/报告），精确集合断言，不用阈值。
            CHECK(pages.size() == 9);
            for (const char *p :
                 {"ribbon.page.home", "ribbon.page.file", "ribbon.page.view", "ribbon.page.data", "ribbon.page.plot",
                  "ribbon.page.script", "ribbon.page.protocol", "ribbon.page.analysis", "ribbon.page.report"})
            {
                bool found = false;
                for (const auto &page : pages)
                    if (page.id == QString::fromLatin1(p))
                    {
                        found = true;
                        break;
                    }
                CHECK(found);
            }
        }

        // 挂载即数据：新包不改注册表/宿主——填一份清单 mount 进去，unmount 原子撤。
        Pack customPack;
        customPack.id = QStringLiteral("pack.custom");
        customPack.name = QStringLiteral("自定义工具箱");
        customPack.docs.append(
            {QStringLiteral("custom.doc"), QStringLiteral("自定义能力"), QStringLiteral("docs/custom.md"), QString()});
        CHECK(toolbox.mount(std::move(customPack)));
        CHECK(toolbox.docs.count() == 6);                      // 新包条目已进表
        CHECK(toolbox.unmount(QStringLiteral("pack.custom"))); // 按包原子撤销
        CHECK(toolbox.docs.count() == 5);
        fprintf(stdout, "[ok] 工具箱：机制唯一（Registry<T>）/ 内容全是数据 / mount-unmount 按包原子装卸\n");
    }

    // 1b) 页/组命名契约（D13 / 验收第 15 条）。
    //
    // 页/组只是 contributes 数据（ribbonPages/ribbonGroups），不再另立槽位表：
    // 每条页/组 id 必须落在 ribbon.* 命名空间，旧方位名/菜单名不得冒充页或组。
    {
        const auto *ext = static_cast<const nextpilot::plotscope::registry::ExtensionRegistry *>(
            application.context().registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension));
        CHECK(ext != nullptr);
        if (ext)
        {
            for (const auto &page : ext->ribbonPages())
            {
                CHECK(page.id.startsWith(QStringLiteral("ribbon.")));
                for (const auto &group : ext->ribbonGroupsOf(page.id))
                    CHECK(group.id.startsWith(QStringLiteral("ribbon.")));
            }
        }
        fprintf(stdout, "[ok] 页/组命名契约（headless）：页与组只以 ribbon.* 声明；零消费者检查见 test_gui\n");
    }

    // 2) 意图执行：CSV 扩展产出 Dataset（一张 CSV = 一张表）
    Result<IntentResult> loaded = application.commands().execute(loadIntent(csv));
    assert(loaded);
    const DatasetId id = loaded.value().payload.toInt();
    const Dataset *ds = plotscope_test::datasetHub(application.context()).get(id);
    assert(ds != nullptr);

    // 2a-0) 归并的**行为锁**：CSV 必须走统一摄取管道，
    //       于是数据集名是管道生成的 "src<源id>_<解析器id>"，
    //       而不是旧路径里驱动自己起的名字（文件名）。
    //       这条断言的意义：将来谁把 CSV 退回"驱动自己读文件"，测试立刻红。
    assert(ds->name().startsWith(QStringLiteral("src")));
    assert(ds->name().endsWith(QStringLiteral("_csv")));

    // 2a) 多表模型：一张表，表内两列 typed 列，共享 3 行时间轴
    assert(ds->tableCount() == 1);
    const Table *t = ds->table(0);
    assert(t->rowCount() == 3);
    assert(t->columns.size() == 2);
    assert(t->column(QStringLiteral("roll")) != nullptr);
    assert(t->column(QStringLiteral("pitch")) != nullptr);
    assert(t->column(QStringLiteral("roll"))->type == ValueType::F64);
    // 时间轴本体在 Rust；C++ 只存 O(1) 元数据（首/末时间），不复制整条数组。
    assert(t->firstTimeNs == 0);
    assert(t->lastTimeNs == 2000000000);
    fprintf(stdout, "[ok] Dataset = 多张二维表；C++ 仅存首尾时间元数据（时间轴本体在 Rust）\n");

    // 2b) 通道投影：table.column -> (秒,值) f64 序列
    const auto ch = ds->channel(QStringLiteral("demo.roll"));
    assert(ch.has_value());
    assert(ch->size() == 3);
    assert(ch->time.first() == 0.0 && ch->time.last() == 2.0);
    assert(ch->value.at(1) == 1.5);
    fprintf(stdout, "[ok] 通道投影 table.column 产出绘图用 (t_sec, value) 序列\n");

    // 2b-2) 有界读取：cap 是硬上限，绝不返回超过 cap 的点（kernel 内等步长抽稀）。
    const auto capped = ds->channel(QStringLiteral("demo.roll"), /*cap=*/2);
    assert(capped.has_value() && capped->size() == 2);
    fprintf(stdout, "[ok] readWindow cap 硬上限：请求 2 点只读 2 点（不全量物化）\n");

    // 2c) Rust kernel 是数据地基：C++ 只持句柄，算子与缓存全部委托 Rust C ABI。
    assert(ds->nativeHandle() != nullptr); // 数据本体由 Rust PsDataset 持有
    // LOD 抽稀：把 3 点压到 2 个像素桶，Rust 返回 (x,min,max) 三元组。
    const auto lod = ds->lodMinMax(QStringLiteral("demo"), QStringLiteral("roll"), 0, 2000000000, 2);
    assert(!lod.isEmpty() && lod.size() <= 2);
    fprintf(stdout, "[ok] LOD 抽稀在 Rust 侧完成（%d 个三元组）\n", int(lod.size()));
    // 统计算子（ps_stats_series）：roll = 1.0/1.5/2.0，均值 1.5、最小 1、最大 2。
    const auto st = ds->stats(ch->value, /*withMedian=*/true);
    assert(st.has_value());
    assert(st->count == 3);
    assert(std::fabs(st->mean - 1.5) < 1e-9);
    assert(std::fabs(st->min - 1.0) < 1e-9 && std::fabs(st->max - 2.0) < 1e-9);
    fprintf(stdout, "[ok] 统计/滤波/抽取算子委托 Rust ps-ops（mean=%.2f）\n", st->mean);
    // 抽取（ps_decimate_series）：factor=2 点数约减半。
    QVector<double> dt, dv;
    const int decRc = ds->decimate(2, ch->time, ch->value, dt, dv); // 副作用不能放进 assert（NDEBUG 会消除）
    assert(decRc == 0);
    assert(dt.size() < ch->size() && dt.size() >= 1);
    fprintf(stdout, "[ok] 抗混叠抽取 factor=2：%d -> %d 点\n", int(ch->size()), int(dt.size()));

    // 2d) 缓存（ps-cache）：同一数据集写盘后按源文件指纹还原，schema 与列值一致。
    {
        const QString cachePath = csv + QStringLiteral(".psc");
        const QFileInfo fi(csv);
        const bool cacheSaved = ds->saveCache(cachePath, fi.size(), fi.lastModified().toMSecsSinceEpoch());
        assert(cacheSaved);
        QString cacheErr;
        auto restored = Dataset::loadCache(cachePath, fi.size(), fi.lastModified().toMSecsSinceEpoch(), &cacheErr);
        assert(restored.has_value());
        assert(restored->nativeHandle() != nullptr);
        assert(restored->tableCount() == 1);
        const auto rch = restored->channel(QStringLiteral("demo.roll"));
        assert(rch.has_value() && rch->size() == 3);
        assert(std::fabs(rch->value.at(1) - 1.5) < 1e-9);
        // 指纹不匹配应过期（size+1）。
        auto stale = Dataset::loadCache(cachePath, fi.size() + 1, fi.lastModified().toMSecsSinceEpoch());
        assert(!stale.has_value());
        fprintf(stdout, "[ok] ps-cache 指纹命中还原 + 指纹过期失效\n");
    }

    // 2e) ULog 扩展：复用旧 extension 的协议算法，流式灌入 Rust typed 表。
    //     合成 9000 行（跨 kChunkRows=4096 三批），验证多表 / typed 列 / 微秒时间轴 / 缓存。
    {
        qint64 firstUs = 0, lastUs = 0;
        const int rows = 9000;
        const QString ulg = writeUlog(dir, rows, &firstUs, &lastUs);
        Intent ui;
        ui.op = QStringLiteral("data.load");
        ui.params[QStringLiteral("path")] = ulg;
        ui.params[QStringLiteral("format")] = QStringLiteral("ulog");
        Result<IntentResult> uloaded = application.commands().execute(ui);
        if (!uloaded)
            fprintf(stderr, "[diag] ULog 加载失败: %s / %s\n", uloaded.error().code.toUtf8().constData(),
                    uloaded.error().message.toUtf8().constData());
        assert(uloaded);
        const DatasetId uid = uloaded.value().payload.toInt();
        const Dataset *uds = plotscope_test::datasetHub(application.context()).get(uid);
        assert(uds != nullptr);
        assert(uds->format() == QStringLiteral("ulog"));

        // 归并的**行为锁**：ULog 必须走统一摄取管道，
        // 于是数据集名是管道生成的 "src<源id>_<解析器id>"，
        // 而不是旧路径里驱动自己起的名字（文件名）。
        // 这条断言的意义：将来谁把 ULog 退回"驱动自己读文件"，测试立刻红。
        assert(uds->name().startsWith(QStringLiteral("src")));
        assert(uds->name().endsWith(QStringLiteral("_ulog")));

        // 多张 typed 表：sensor 数值表 + events + facts 元数据表
        if (uds->tableCount() < 3)
        {
            fprintf(stderr, "[diag] ULog 表数=%d:", uds->tableCount());
            for (int i = 0; i < uds->tableCount(); ++i)
                fprintf(stderr, " %s", uds->table(i)->name.toUtf8().constData());
            fprintf(stderr, "\n");
        }
        assert(uds->tableCount() >= 3);
        const Table *sensor = uds->table(QStringLiteral("sensor"));
        assert(sensor != nullptr);
        assert(sensor->rowCount() == rows);
        // typed 列：x=F32、y=U16（协议算法保留原始字段类型）
        const Column *cx = sensor->column(QStringLiteral("x"));
        const Column *cy = sensor->column(QStringLiteral("y"));
        assert(cx != nullptr && cx->type == ValueType::F32);
        assert(cy != nullptr && cy->type == ValueType::U16);
        // ULog 原生 U64 微秒，parser 入口 ×1000 转纳秒轴——首尾时间精确
        assert(sensor->firstTimeNs == firstUs * 1000);
        assert(sensor->lastTimeNs == lastUs * 1000);
        fprintf(stdout, "[ok] ULog 流式加载 %d 行（跨 3 批）：多表 + typed 列 F32/U16 + 纳秒时间轴精确\n", rows);

        // 全量取值核对（cap 提到行数）：x=i*0.5、y=i%1000，首行/末行精确
        const auto xview = uds->channel(QStringLiteral("sensor"), QStringLiteral("x"), rows);
        assert(xview.has_value() && xview->size() == rows);
        assert(std::fabs(xview->value.first() - 0.0) < 1e-5);
        assert(std::fabs(xview->value.last() - (rows - 1) * 0.5) < 1e-3);
        const auto yview = uds->channel(QStringLiteral("sensor"), QStringLiteral("y"), rows);
        assert(yview.has_value() && yview->size() == rows);
        assert(yview->value.last() == (rows - 1) % 1000);
        fprintf(stdout, "[ok] ULog typed 列值精确（F32 x / U16 y 跨批尾批 flush 正确）\n");

        // 元数据小表：events（L 段）与 facts（头信息）
        assert(uds->table(QStringLiteral("events")) != nullptr);
        assert(uds->table(QStringLiteral("events"))->rowCount() == 1);
        assert(uds->table(QStringLiteral("facts")) != nullptr);
        fprintf(stdout, "[ok] ULog 元数据段 L/I 落表（events/facts）\n");

        // 缓存命中：format 改为 ulog 还原，schema 一致
        {
            const QFileInfo fi(ulg);
            QString ce;
            // 缓存按 (源文件, 解析器) 粒度落盘：<source>.<parserId>.psc。
            // 同一份源喂多个解析器时各有各的缓存，不会互相覆盖。
            auto restored = Dataset::loadCache(ulg + QStringLiteral(".ulog.psc"), fi.size(),
                                               fi.lastModified().toMSecsSinceEpoch(), &ce);
            assert(restored.has_value());
            assert(restored->table(QStringLiteral("sensor")) != nullptr);
            assert(restored->table(QStringLiteral("sensor"))->rowCount() == rows);
            fprintf(stdout, "[ok] ULog 数据集 ps-cache 指纹命中还原\n");
        }
    }

    // 3) 意图执行：plot 模块按 table.column 编译出 PlotSpec
    Result<IntentResult> rendered = application.commands().execute(renderIntent(id, QStringLiteral("demo.pitch")));
    assert(rendered);
    const QVariantMap spec = rendered.value().payload.toMap();
    assert(spec.value(QStringLiteral("type")).toString() == QStringLiteral("timeseries"));
    assert(spec.value(QStringLiteral("column")).toString() == QStringLiteral("pitch"));
    assert(spec.value(QStringLiteral("valueType")).toString() == QStringLiteral("F64"));
    fprintf(stdout, "[ok] 意图 plot.render 产出 PlotSpec（含 table/column/valueType）\n");

    // 3b) 脚本自动化：Lua 通过门面 ps.* 发意图，与 GUI/CLI 走同一执行器。
    //     脚本里不认识 CSV/plot 模块，只认识 ps 门面。
    {
        const QString script = QStringLiteral("local id = ps.data.load('%1', 'csv', 100)\n"
                                              "ps.log('script loaded dataset ' .. id)\n"
                                              "local spec = ps.plot.render(id, 'demo.roll')\n"
                                              "assert(spec.type == 'timeseries')\n"
                                              "assert(spec.column == 'roll')\n")
                                   .arg(csv);
        Intent runScript;
        runScript.op = QStringLiteral("script.run");
        runScript.params[QStringLiteral("source")] = script.toUtf8();

        application.recorder().clear();
        application.recorder().setRecording(true);
        Result<IntentResult> sr = application.commands().execute(runScript);
        application.recorder().setRecording(false);
        assert(sr);
        fprintf(stdout, "[ok] Lua 脚本通过 ps 门面执行成功（headless，无 QWidget）\n");

        // 3c) 录制：脚本调用产生的业务意图被录成 Job（不含 script.run 本身）
        assert(application.recorder().size() == 2);
        const Job recorded = application.recorder().toJob();
        assert(recorded.at(0).op == QStringLiteral("data.load"));
        assert(recorded.at(1).op == QStringLiteral("plot.render"));
        fprintf(stdout, "[ok] 脚本操作被录制成 2 条业务意图的可回放 Job\n");

        // 3d) 回放：移除脚本数据集后重放 Job，得到相同 PlotSpec —— 闭环成立。
        //     稳定 id=100 让回放与会话状态无关，不影响主流程的 id=0 数据集。
        plotscope_test::datasetHub(application.context()).remove(100);
        assert(plotscope_test::datasetHub(application.context()).get(100) == nullptr);
        assert(plotscope_test::datasetHub(application.context()).get(id) != nullptr); // 主数据集仍在
        int replayedId = -1;
        QVariantMap replayedSpec;
        for (int i = 0; i < recorded.size(); ++i)
        {
            Result<IntentResult> rr = application.commands().execute(recorded.at(i));
            assert(rr);
            if (recorded.at(i).op == QStringLiteral("data.load"))
                replayedId = rr.value().payload.toInt();
            else
                replayedSpec = rr.value().payload.toMap();
        }
        assert(replayedId >= 0);
        assert(replayedSpec.value(QStringLiteral("column")).toString() == QStringLiteral("roll"));
        assert(replayedSpec.value(QStringLiteral("points")).toInt() == 3);
        fprintf(stdout, "[ok] Job 回放出相同 PlotSpec —— 脚本录制/回放闭环成立\n");
    }

    // 3c) data 派生能力（对应老 datasource 的 DataSourceCommands）：
    //     recent 自动记录 / export 导出活动通道 / clearCache / reload。
    //     全部走宿主系统级 handler，headless 下也能执行。
    {
        auto mk = [](const QString &op) {
            Intent i;
            i.op = op;
            return i;
        };
        // data.load 成功后自动记入最近文件（settings 持久化）。
        Intent recent = mk(QStringLiteral("data.recent"));
        Result<IntentResult> rr = application.commands().execute(recent);
        CHECK(rr);
        const QStringList recents = rr.value().payload.toStringList();
        CHECK(recents.contains(csv));
        fprintf(stdout, "[ok] data.recent：data.load 成功后最近文件自动记录并可读\n");

        // data.export：把 CSV 数据集的活动列导出成新 CSV 文件。
        const QString outCsv = dir.filePath(QStringLiteral("exported.csv"));
        Intent exp = mk(QStringLiteral("data.export"));
        exp.params[QStringLiteral("dataset")] = id;
        exp.params[QStringLiteral("path")] = outCsv;
        Result<IntentResult> er = application.commands().execute(exp);
        if (!er)
            fprintf(stderr, "[diag] data.export 失败: %s / %s\n", er.error().code.toUtf8().constData(),
                    er.error().message.toUtf8().constData());
        CHECK(er);
        CHECK(QFile::exists(outCsv));
        {
            QFile f(outCsv);
            CHECK(f.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(f.readAll()).contains(QStringLiteral("time")));
            f.close();
        }
        fprintf(stdout, "[ok] data.export：经 Dataset::channel 取数写出 CSV（有界抽稀）\n");

        // data.reload：重载活动源，重新走 data.load（有 sources 支撑）。
        application.context().setActiveSourceId(plotscope_test::sourceHub(application.context()).ids().first());
        Intent rel = mk(QStringLiteral("data.reload"));
        Result<IntentResult> rer = application.commands().execute(rel);
        if (!rer)
            fprintf(stderr, "[diag] data.reload 失败: %s / %s\n", rer.error().code.toUtf8().constData(),
                    rer.error().message.toUtf8().constData());
        CHECK(rer);
        fprintf(stdout, "[ok] data.reload：活动源经 data.load 同一路径重载\n");

        // data.clearCache：删除 .psc 缓存（无缓存时返回 0 也算成功）。
        Intent cc = mk(QStringLiteral("data.clearCache"));
        Result<IntentResult> cr = application.commands().execute(cc);
        CHECK(cr);
        CHECK(cr.value().payload.toInt() >= 0);
        fprintf(stdout, "[ok] data.clearCache：解析缓存清理成功（清掉 %d 个）\n", cr.value().payload.toInt());

        // data.remove：无效 id 明确失败（不误删真实源）；有效路径在 GUI 垃圾桶处验证。
        {
            Intent rr = mk(QStringLiteral("data.remove"));
            rr.params[QStringLiteral("id")] = -9999;
            Result<IntentResult> rm = application.commands().execute(rr);
            CHECK(!rm);
            fprintf(stdout, "[ok] data.remove：无效源 id 明确失败，不误删\n");
        }

        // --- 工作区数据源配置：data.load 自动记录 + workspace 意图 ---
        {
            using namespace nextpilot::plotscope::foundation;
            using namespace nextpilot::plotscope::dataset;
            using namespace nextpilot::plotscope::intent;
            using namespace nextpilot::plotscope::uischema;
            using namespace nextpilot::plotscope::registry;
            using namespace nextpilot::plotscope::parser;
            namespace parser = nextpilot::plotscope::parser; // 限定名 parser:: 需别名
            using namespace nextpilot::plotscope::context;
            // data.load（上面已成功加载 csv）应已把来源记入 ws/data/sources。
            WorkspaceDataConfig cfg = WorkspaceDataConfig::load(application.context().settings());
            CHECK(!cfg.sources.isEmpty());
            const SourceSpec *rec = cfg.findByOrigin(csv);
            CHECK(rec != nullptr);
            CHECK(rec->kind == QStringLiteral("file"));
            CHECK(!rec->parserIds.isEmpty());
            fprintf(stdout, "[ok] data.load 成功后自动记入工作区配置（来源+解析器）\n");

            // 序列化往返：toJson -> fromJson 后字段不丢。
            const QJsonObject blob = cfg.toJson();
            const WorkspaceDataConfig round = WorkspaceDataConfig::fromJson(blob);
            CHECK(round.sources.size() == cfg.sources.size());
            CHECK(round.findByOrigin(csv) != nullptr);
            fprintf(stdout, "[ok] WorkspaceDataConfig JSON 往返：字段不丢\n");

            // 手动加一条派生配方（只存配方，不存结果数组），再保存/读取。
            SourceSpec withRecipe = *cfg.findByOrigin(csv);
            DeriveRecipeSpec dr;
            dr.sourceOrigin = csv;
            dr.table = QStringLiteral("csv");
            dr.column = QStringLiteral("value");
            dr.filter = QStringLiteral("absolute");
            dr.paramsJson = QStringLiteral("{}");
            withRecipe.deriveRecipes << dr;
            cfg.upsert(withRecipe);
            CHECK(cfg.save(application.context().settings()));
            const WorkspaceDataConfig reread = WorkspaceDataConfig::load(application.context().settings());
            CHECK(reread.findByOrigin(csv) != nullptr);
            CHECK(reread.findByOrigin(csv)->deriveRecipes.size() == 1);
            // 关键：配置里只有配方字符串，没有任何时间/数值数组（不存数据本体）。
            const QJsonObject sourceJson = reread.findByOrigin(csv)->toJson();
            CHECK(!sourceJson.contains(QStringLiteral("time")));
            CHECK(!sourceJson.contains(QStringLiteral("value")));
            CHECK(sourceJson.contains(QStringLiteral("deriveRecipes")));
            fprintf(stdout, "[ok] 派生配方只存算子+参数，不存结果数组\n");

            // data.workspace.list / save：可读、可 flush。
            Result<IntentResult> wl = application.commands().execute(mk(QStringLiteral("data.workspace.list")));
            CHECK(wl);
            CHECK(!wl.value().payload.toByteArray().isEmpty());
            Result<IntentResult> ws = application.commands().execute(mk(QStringLiteral("data.workspace.save")));
            CHECK(ws);
            fprintf(stdout, "[ok] data.workspace.list/save：配置可读可落盘\n");

            // data.workspace.restore：重放 data.load（record=false 不重复记录）。
            const int sourcesBefore = cfg.sources.size();
            Result<IntentResult> wr = application.commands().execute(mk(QStringLiteral("data.workspace.restore")));
            CHECK(wr);
            const QVariantMap stat = wr.value().payload.toMap();
            CHECK(stat.value(QStringLiteral("sources")).toInt() >= 1);
            // 恢复不能把源重复记进配置（record=false 生效）。
            const WorkspaceDataConfig afterRestore = WorkspaceDataConfig::load(application.context().settings());
            CHECK(afterRestore.sources.size() == sourcesBefore);
            fprintf(stdout, "[ok] data.workspace.restore：重放 data.load，不重复记录源\n");
        }
    }

    // 4) 卸载隔离：关掉绘图模块后，CSV 仍能加载，数据不消失
    CHECK(application.extensions().deactivateExtension(QStringLiteral("mod.plot")));
    CHECK(!application.extensions().isActivated(QStringLiteral("mod.plot")));
    Result<IntentResult> stillLoads = application.commands().execute(loadIntent(csv));
    assert(stillLoads);
    assert(plotscope_test::datasetHub(application.context()).get(id) != nullptr);
    fprintf(stdout, "[ok] 卸载 plot 模块后 CSV 仍可用，数据未丢失\n");

    // 5) 从工具箱撤销 CSV 驱动后，data.load format=csv 不再可执行（能力随注册表撤销）。
    //    注意：撤销驱动 ≠ 卸载模块，模块三个模块仍在。
    CHECK(toolbox.unregisterDriver(QStringLiteral("csv")));
    CHECK(!toolbox.contains(QStringLiteral("csv")));
    // M2.8：toolbox.count() 已改为 RegistryNode 口径（packs 表数，diag.registries 用）；
    // 这里的本意是"恰好剩一个驱动（ulog）"，改用 drivers().size() 保持原断言语义。
    CHECK(toolbox.drivers().size() == 5); // 剩 ulog + mdf4 + blf + apbin + rosbag2（csv 及其包已原子撤销）
    Result<IntentResult> noHandler = application.commands().execute(loadIntent(csv));
    CHECK(!noHandler);
    CHECK(noHandler.error().code == QStringLiteral("eformat"));
    fprintf(stdout, "[ok] 从工具箱撤销 CSV 驱动后能力被精确撤销（eformat）\n");

    // 5b) 工具箱隔离：撤掉 CSV 不影响 ULog；再撤 ULog 后 ulog 能力精确撤销。
    {
        qint64 firstUs = 0, lastUs = 0;
        const QString ulg = writeUlog(dir, 6000, &firstUs, &lastUs);
        Intent ui;
        ui.op = QStringLiteral("data.load");
        ui.params[QStringLiteral("path")] = ulg;
        ui.params[QStringLiteral("format")] = QStringLiteral("ulog");
        Result<IntentResult> stillLoads = application.commands().execute(ui); // CSV 已撤，ULog 仍在
        CHECK(stillLoads);
        CHECK(toolbox.unregisterDriver(QStringLiteral("ulog")));
        // 注意：撤销 csv 时已按包原子撤掉 pack.common（csv + custom-protocol），
        // 这里无需也不能再单独撤 custom-protocol。
        Result<IntentResult> noUlog = application.commands().execute(ui);
        CHECK(!noUlog && noUlog.error().code == QStringLiteral("eformat"));
        // M2.8：count() 已改 packs 口径，此处断言"驱动全撤"改用 drivers().size()。
        CHECK(toolbox.drivers().size() == 4); // 只剩 mdf4 + blf + apbin + rosbag2
        CHECK(toolbox.contains(QStringLiteral("mdf4")));
        fprintf(stdout, "[ok] 工具箱隔离：撤 CSV 不影响 ULog；撤 ULog 后 ulog 能力精确撤销\n");

        // 重新自注册验证可逆（工具箱可热插，不留悬空能力）。
        nextpilot::plotscope::ext::registerBuiltinFormats(toolbox);
        CHECK(toolbox.drivers().size() == 7); // 回到全量装配
    }

    // 6) Job 序列化往返
    Job job;
    job.append(loadIntent(csv));
    job.append(renderIntent(id, QStringLiteral("demo.roll")));
    Result<void> parseErr;
    Job restored = Job::fromJson(job.toJson(), &parseErr);
    assert(parseErr);
    assert(restored.size() == 2);
    fprintf(stdout, "[ok] Job JSON 序列化往返\n");

    // 7) 百万行压力：验证流式加载 + 有界读取，C++ 侧内存与行数无关。
    //    用 20 万行（CI 友好）即可证明三条不变量；行数可放大到百万而不改代码路径。
    //    直接走 Dataset::appendFrame 分块灌入，模拟 CSV 扩展的加载方式。
    {
        constexpr qint64 kRows = 200000;
        constexpr int kBatch = 4096;
        Dataset big = Dataset::create(QStringLiteral("big"), QStringLiteral("stress"));
        QVector<TimeNs> tbuf(kBatch);
        QVector<double> vbuf(kBatch);
        QVector<FrameColumn> cols(1);
        cols[0].name = QStringLiteral("sig");
        cols[0].unit = QString();
        cols[0].type = ValueType::F64;
        cols[0].values = vbuf.constData();
        cols[0].nulls = nullptr;

        qint64 written = 0;
        while (written < kRows)
        {
            const int n = static_cast<int>(qMin<qint64>(kBatch, kRows - written));
            for (int i = 0; i < n; ++i)
            {
                const qint64 r = written + i;
                tbuf[i] = static_cast<TimeNs>(r) * 1000; // 每行 1ms → 微秒
                vbuf[i] = static_cast<double>(r % 1000);
            }
            QString err;
            const bool appended = big.appendFrame(QStringLiteral("trace"), tbuf.constData(), n, cols, &err);
            assert(appended && err.isEmpty());
            (void)appended; // Release(NDEBUG) 下 assert 为空，避免 unused 警告
            written += n;
        }
        big.refreshSchema();

        const Table *bt = big.table(QStringLiteral("trace"));
        assert(bt != nullptr && bt->rows == kRows);
        // 拷成局部值：Table* 指向 Dataset 内部 QVector，后续 channel() 等调用后不能假设仍有效。
        const TimeNs traceFirstNs = bt->firstTimeNs;
        const TimeNs traceLastNs = bt->lastTimeNs;
        assert(traceFirstNs == 0);
        assert(traceLastNs == (kRows - 1) * 1000);
        fprintf(stdout, "[ok] 流式灌入 %lld 行：schema 只存首尾时间，无 C++ 全量副本\n", kRows);

        // 有界读取：无论 20 万行，channel 默认只取 kDefaultWindowPoints（4096）点。
        const auto w = big.channel(QStringLiteral("trace.sig"));
        assert(w.has_value() && w->size() <= Dataset::kDefaultWindowPoints);
        assert(w->size() > 0);
        // 自定义更小的 cap 也严格生效。
        const auto w2 = big.channel(QStringLiteral("trace.sig"), /*cap=*/128);
        assert(w2.has_value() && w2->size() == 128);
        fprintf(stdout, "[ok] 20 万行有界读取：默认 %d 点 / 指定 128 点（与行数无关）\n",
                Dataset::kDefaultWindowPoints);

        // LOD：20 万行压到 800 个像素桶，三元组数恒定在 px 量级。
        const auto blod =
            big.lodMinMax(QStringLiteral("trace"), QStringLiteral("sig"), traceFirstNs, traceLastNs, /*px=*/800);
        assert(!blod.isEmpty() && blod.size() <= 800);
        fprintf(stdout, "[ok] 20 万行 LOD 抽稀到 %d 个三元组（px 有界）\n", int(blod.size()));
    }

    // ========================================================================
    // 协议解析器（kind=message）：自述 + configure + parse 的契约
    // ========================================================================
    {
        // NMEA 已随 gnss 包自注册进工具箱；注册表按 kind=message 可查。
        const QList<IMessageParser *> parsers = toolbox.messageParsers();
        CHECK(parsers.size() >= 1);
        IMessageParser *nmea = toolbox.messageParser(QStringLiteral("nmea"));
        CHECK(nmea != nullptr);
        CHECK(nmea->provider() == QStringLiteral("pack.gnss"));

        // 自述四要素：协议名 / 使用范围（领域+用途）/ 支持 transfer / 配置 schema。
        CHECK(nmea->protocolName() == QStringLiteral("NMEA 0183"));
        CHECK(nmea->domain() == Domain::Gnss);
        CHECK(!nmea->usage().isEmpty());
        CHECK(nmea->supportedTransports().contains(MessageTransport::Serial));
        CHECK(nmea->supportedTransports().contains(MessageTransport::Udp));
        CHECK(nmea->configSchema().value(QStringLiteral("fields")).toArray().size() >= 1);
        // 按 transport 反查（对话框/CLI 据此过滤）。
        CHECK(toolbox.messageParsersByTransport(MessageTransport::Serial).contains(nmea));
        CHECK(toolbox.messageParserForProtocol(QStringLiteral("nmea")) == nmea);
        fprintf(stdout, "[ok] 协议解析器自述：协议名/领域+用途/transfer/schema 四要素齐全，注册表可查\n");

        // 直接实例化一个独立样本：默认内置模板可用（无 configure 也能 parse）。
        nextpilot::plotscope::ext::NmeaMessageParser p;
        CHECK(p.templateCount() >= 3);
        // 标准 GGA 句（校验和 47 与 payload 自洽）。
        const QByteArray gga = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47\r\n";
        DecodedFrame f;
        CHECK(p.parse(gga, f));
        CHECK(f.protocol == QStringLiteral("nmea"));
        CHECK(f.frameName == QStringLiteral("GGA"));
        CHECK(f.checksumOk);
        CHECK(!f.fields.isEmpty());

        // configure：从传入参数取 database_path，不读全局。
        // 用临时文件放一个只含 RMC 的精简模板，configure 后应只认 RMC。
        QTemporaryDir tplDir;
        const QString tpl = tplDir.path() + QStringLiteral("/tpl.json");
        {
            QFile out(tpl);
            CHECK(out.open(QIODevice::WriteOnly | QIODevice::Text));
            const QByteArray json =
                R"({"sentences":[{"key":"RMC","fields":[{"name":"speed","index":7,"type":"number","label":"Speed"}]}]})";
            out.write(json);
            out.close();
        }
        QJsonObject params;
        params.insert(QStringLiteral("database_path"), tpl);
        CHECK(p.configure(params, nullptr));
        // parse GGA → 模板已经没有 GGA，应标记 unknown。
        DecodedFrame f2;
        CHECK(p.parse(gga, f2));
        CHECK(f2.unknown);
        // parse RMC → 能用新模板解出 speed 字段。
        const QByteArray rmc = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,,,*3D\r\n";
        DecodedFrame f3;
        CHECK(p.parse(rmc, f3));
        CHECK(!f3.unknown);
        bool sawSpeed = false;
        for (const DecodedField &d : f3.fields)
            if (d.name == QStringLiteral("speed"))
                sawSpeed = true;
        CHECK(sawSpeed);
        fprintf(stdout, "[ok] 协议 configure：只从传入 database_path 取模板（不读全局），parse 随模板切换\n");

        // param() 点分嵌套 + 缺省回退：不存在的键返回 fallback，绝不取全局。
        QJsonObject nested;
        nested.insert(QStringLiteral("time"), QJsonObject{{QStringLiteral("mode"), QStringLiteral("column")}});
        CHECK(p.configure(nested, nullptr));
        CHECK(p.param(QStringLiteral("time.mode")).toString() == QStringLiteral("column"));
        CHECK(p.param(QStringLiteral("missing.key"), QStringLiteral("fallback")).toString() ==
              QStringLiteral("fallback"));
        fprintf(stdout, "[ok] 协议参数：param() 支持点分嵌套 + 缺省回退，参数只在实例内生效\n");
    }

    // 7) T6.3 包可卸性（AC-22 判定第 2 条）：blf / apbin 按包原子撤销，格式能力随之消失。
    {
        const int before = toolbox.drivers().size();
        CHECK(toolbox.unmount(QStringLiteral("pack.blf")));
        CHECK(!toolbox.contains(QStringLiteral("blf")));
        CHECK(toolbox.drivers().size() == before - 1);
        CHECK(toolbox.unmount(QStringLiteral("pack.apbin")));
        CHECK(!toolbox.contains(QStringLiteral("apbin")));
        CHECK(toolbox.drivers().size() == before - 2);
        // 其它格式不受牵连（原子撤销互不串味）
        CHECK(toolbox.contains(QStringLiteral("mdf4")));
        CHECK(toolbox.contains(QStringLiteral("rosbag2")));
        fprintf(stdout, "[ok] pack.blf / pack.apbin 可按包原子卸载，格式能力同步消失\n");
    }

    // 8) c3 三个贡献点（ViewTitleAction / ItemContext / ThemeToken）
    {
        Pack pack;
        pack.id = QStringLiteral("pack.c3-test");
        pack.name = QStringLiteral("c3 测试包");
        ViewTitleActionSpec t1;
        t1.viewId = QStringLiteral("plot.workspace");
        t1.commandId = QStringLiteral("figure.export.png");
        t1.order = 2;
        t1.group = QStringLiteral("export");
        ViewTitleActionSpec t0 = t1;
        t0.commandId = QStringLiteral("figure.refresh");
        t0.order = 1;
        ItemContextSpec c1;
        c1.viewId = QStringLiteral("data.table");
        c1.commandId = QStringLiteral("data.remove");
        c1.when = QStringLiteral("item.multiSelect");
        c1.domain = QStringLiteral("data"); // 键空间归属（字符串），不是包的领域枚举
        c1.order = 1;
        ThemeTokenSpec tk;
        tk.id = QStringLiteral("plot.cursor");
        tk.fallback = QStringLiteral("#ff00ff");
        pack.viewTitleActions << t1 << t0;
        pack.itemContexts << c1;
        pack.themeTokens << tk;
        // Pack 含 unique_ptr 解析器，只能移动：mount 之后 pack 不再使用。
        CHECK(toolbox.mount(std::move(pack)));
        // 按视图裁剪 + order 排序：工作台只拿到本视图的条目，不用自己翻表
        const auto titles = toolbox.titleActionsFor(QStringLiteral("plot.workspace"));
        CHECK(titles.size() == 2);
        CHECK(titles[0].commandId == QStringLiteral("figure.refresh"));
        CHECK(toolbox.titleActionsFor(QStringLiteral("other.view")).isEmpty());
        const auto items = toolbox.itemContextsFor(QStringLiteral("data.table"));
        CHECK(items.size() == 1);
        CHECK(items[0].domain == QStringLiteral("data"));
        CHECK(items[0].provider == QStringLiteral("pack.c3-test"));
        CHECK(toolbox.themeFallback(QStringLiteral("plot.cursor")) == QStringLiteral("#ff00ff"));
        CHECK(toolbox.themeFallback(QStringLiteral("nope")).isEmpty());
        // 原子卸载：四张表同时清空，不牵连其它包
        CHECK(toolbox.unmount(QStringLiteral("pack.c3-test")));
        CHECK(toolbox.titleActionsFor(QStringLiteral("plot.workspace")).isEmpty());
        CHECK(toolbox.itemContextsFor(QStringLiteral("data.table")).isEmpty());
        CHECK(toolbox.themeTokensAll().isEmpty());
        fprintf(stdout, "[ok] c3 贡献点：随包原子装卸、按视图裁剪、令牌兜底色可查\n");
    }

    // === N5-N7 / D10-D12 三项架构裁定落地 ===
    {
        using nextpilot::plotscope::registry::Registry;
        // D10 贡献点启动期冻结：freeze 后写操作全拒，查询仍可用。
        Registry<int> reg;
        CHECK(reg.insert(QStringLiteral("a"), 1));
        CHECK(reg.insert(QStringLiteral("b"), 2));
        CHECK(!reg.isFrozen());
        reg.freeze();
        CHECK(reg.isFrozen());
        CHECK(!reg.insert(QStringLiteral("c"), 3));
        CHECK(!reg.remove(QStringLiteral("a")));
        reg.clear();
        CHECK(reg.count() == 2); // clear 被冻结拒绝
        CHECK(reg.value(QStringLiteral("a"), 0) == 1);
        CHECK(reg.keys().size() == 2);

        // D11 服务定位 domain.service：<域>.<名> id 命名 + 类型安全查询。
        using nextpilot::plotscope::intent::ServiceLocator;
        CHECK(ServiceLocator::isValidId(QStringLiteral("domain.service.plot.axes")));
        CHECK(!ServiceLocator::isValidId(QStringLiteral("plot.axes")));
        ServiceLocator svc;
        int dummy = 42;
        CHECK(svc.registerService(QStringLiteral("domain.service.test.value"), &dummy, QStringLiteral("int")));
        CHECK(!svc.registerService(QStringLiteral("domain.service.test.value"), &dummy,
                                   QStringLiteral("int"))); // 重复拒绝
        CHECK(svc.service<int>(QStringLiteral("domain.service.test.value"), QStringLiteral("int")) == &dummy);
        CHECK(svc.service<int>(QStringLiteral("domain.service.test.value"), QStringLiteral("double")) ==
              nullptr); // 类型不符
        CHECK(svc.count() == 1);

        // D12 headless NullContributionSink：只校验不呈现。合法包零错误；坏包暴露问题。
        using nextpilot::plotscope::registry::NullContributionSink;
        using nextpilot::plotscope::registry::Pack;
        using nextpilot::plotscope::registry::UiAction;
        Pack good;
        good.id = QStringLiteral("pack.null-test");
        UiAction ua;
        ua.id = QStringLiteral("a.test");
        ua.label = QStringLiteral("测试");
        good.uiActions << ua;
        QStringList errs;
        CHECK(NullContributionSink::accept(good, &errs));
        CHECK(errs.isEmpty());
        Pack bad; // 无 id + 空 id 贡献 → 应被拒
        UiAction badUa;
        badUa.id.clear();
        bad.uiActions << badUa;
        CHECK(!NullContributionSink::accept(bad, &errs));
        CHECK(errs.size() >= 2);
        fprintf(stdout, "[ok] D10 冻结 / D11 domain.service 服务定位 / D12 NullContributionSink 校验\n");
    }

    // === D18a：协议 UI 归模块呈现层，外壳零业务对话框 ===
    {
#ifndef PS_TEST_SRC_ROOT
#error "D18a 归属断言需要 PS_TEST_SRC_ROOT 编译定义"
#endif
        const QString srcRoot = QStringLiteral(PS_TEST_SRC_ROOT);
        // 对话框物理位置：必须在 modules/protocol/gui，不在 gui/shell。
        CHECK(
            QFile::exists(srcRoot + QStringLiteral("/src/application/modules/protocol/gui/ProtocolEditorDialog.cpp")));
        CHECK(QFile::exists(srcRoot +
                            QStringLiteral("/src/application/modules/protocol/gui/ProtocolInspectorDialog.cpp")));
        CHECK(!QFile::exists(srcRoot + QStringLiteral("/src/application/gui/shell/ProtocolEditorDialog.cpp")));
        CHECK(!QFile::exists(srcRoot + QStringLiteral("/src/application/gui/shell/ProtocolInspectorDialog.cpp")));
        // ps_gui 的源文件清单不再含任何协议对话框（外壳不编译业务 UI）。
        QFile guiCmake(srcRoot + QStringLiteral("/src/application/gui/CMakeLists.txt"));
        CHECK(guiCmake.open(QIODevice::ReadOnly));
        const QString guiCmakeText = QString::fromUtf8(guiCmake.readAll());
        CHECK(!guiCmakeText.contains(QStringLiteral("ProtocolEditorDialog.cpp")));
        CHECK(!guiCmakeText.contains(QStringLiteral("ProtocolInspectorDialog.cpp")));
        // 启动器表头存在于 libs/registry（外壳与模块呈现层的双向解耦点）。
        CHECK(QFile::exists(srcRoot + QStringLiteral("/src/libs/registry/include/DialogLauncherHub.h")));
        fprintf(stdout, "[ok] D18a：协议对话框归 modules/protocol/gui，外壳零业务对话框\n");
    }

    // view action 注销闭环：独立 App 实例，卸载 data 模块后 data.table.open 不再可派发，
    // 重新激活后恢复（headless 无 UI，handler 命中但以 Unsupported 拒绝）。
    {
        App isolated{};
        CHECK(isolated.startup(true).isEmpty());
        CHECK(isolated.extensions().isActivated(QStringLiteral("mod.data")));

        const int before{isolated.context().interactions().count()};
        Result<QVariant> live{QVariant()};
        CHECK(isolated.context().interactions().dispatchViewAction(QStringLiteral("data.table.open"), QVariantMap(),
                                                                   live));
        CHECK(!live.ok());

        CHECK(isolated.extensions().deactivateExtension(QStringLiteral("mod.data")));
        CHECK(isolated.context().interactions().count() == before - 1);
        Result<QVariant> gone{QVariant()};
        CHECK(!isolated.context().interactions().dispatchViewAction(QStringLiteral("data.table.open"), QVariantMap(),
                                                                    gone));

        CHECK(isolated.extensions().activateByEvent(QStringLiteral("onStartupFinished"), QStringList()).isEmpty());
        CHECK(isolated.context().interactions().count() == before);
        Result<QVariant> back{QVariant()};
        CHECK(isolated.context().interactions().dispatchViewAction(QStringLiteral("data.table.open"), QVariantMap(),
                                                                   back));
        fprintf(stdout, "[ok] 卸载 data 模块后 data.table.open 注销，重新激活后恢复\n");

        // 命令表注销闭环：plot 的命令在 initialize() 注册（不经过 if(ui)），headless 可测。
        // 卸载后 executeCommand 返回 E_NO_COMMAND，重激活后恢复。
        auto *hostServices = &isolated.services();
        CHECK(hostServices != nullptr);
        auto *cmds =
            hostServices->getService<nextpilot::plotscope::workbench::ICommands>(QStringLiteral("vscode.commands"));
        CHECK(cmds != nullptr);
        const QStringList plotCommands = {QStringLiteral("plot.render"), QStringLiteral("plot.channel"),
                                          QStringLiteral("plot.instrument"), QStringLiteral("plot.layout.save"),
                                          QStringLiteral("plot.layout.load")};
        for (const QString &id : plotCommands)
            CHECK(cmds->executeCommand(id, QVariantMap()).error().code != QStringLiteral("E_NO_COMMAND"));

        // 卸载摘净声明式贡献；重激活不重复灌入。
        CHECK(isolated.extensions().deactivateExtension(QStringLiteral("mod.plot")));
        for (const QString &id : plotCommands)
            CHECK(cmds->executeCommand(id, QVariantMap()).error().code == QStringLiteral("E_NO_COMMAND"));
        auto *registry = static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
            isolated.context().registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension));
        CHECK(!registry->isContributionMounted(QStringLiteral("mod.plot")));

        CHECK(isolated.extensions().activateByEvent(QStringLiteral("onStartupFinished"), QStringList()).isEmpty());
        CHECK(registry->isContributionMounted(QStringLiteral("mod.plot")));
        for (const QString &id : plotCommands)
            CHECK(cmds->executeCommand(id, QVariantMap()).error().code != QStringLiteral("E_NO_COMMAND"));
        fprintf(stdout, "[ok] 卸载 plot 后 plot.* 命令注销，重激活后恢复\n");
        fprintf(stdout, "[ok] 卸载后声明式贡献摘净，重激活不重复\n");
    }

    // report.export 的注册/注销已移交 IReportExportHost（由装配根实现并注入），
    // 生命周期回归模块：上面的"report.export 随模块启停"用例已覆盖摘除与恢复，
    // 此处不再在 hub 上裸注册（那会绕开宿主、测不到真实链路）。

    // 收尾：先显式拆模块，再让栈上的 fakeReportHost 析构。App 析构时也会 deactivateAll
    // （幂等），但 application 早于 fakeReportHost 声明、晚于它析构——不在这里先拆，
    // ~App 的 deactivateAll 就会对着已析构的 fake host 做虚调用（Debug 下 pure virtual abort）。
    application.stop();

    fprintf(stdout, "\n全部架构契约测试通过\n");
    return 0;
}

#include "test_architecture.moc"
