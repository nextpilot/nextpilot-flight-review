// 脚本规则命令面接线验收（doctest）：plot.markers.set / script.transform.eval 的
// 注册撤销、Luau 标记规则端到端、Lua 变换求值（luaSource / 表达式兼容 / scriptId
// 经脚本库解析）。dataload 的 data.marker(rule)/data.series 经命令总线消费本命令面，
// 模块间零实现头依赖——本测试只经公开命令 id 与参数契约断言。

#include "doctest/doctest.h"

#include "ScriptRuleContribution.h"

#include "LuaScriptLibrary.h"
#include "Transform.h"

#include "DataEngineService.h"
#include "DataExplorerContribution.h"
#include "IDataEngineService.h"

#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/common/editorService.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QVariantMap>

#include <memory>

namespace {

using namespace nextpilot::plotscope;
using nextpilot::plotscope::contrib::scripting::ScriptRuleContribution;
using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;

// 数据命令测试用最小 EditorService stub：贡献构造只需非空指针，不 rollback。
class StubEditorService final : public workbench::IEditorService
{
public:
    QList<workbench::IWebviewEditor> customEditors() const override { return {}; }
    QString editorViewTypeFor(const workbench::IResourceEditorInput &) const override { return {}; }
    workbench::CustomTextEditorProvider *providerFor(const QString &) const override { return nullptr; }
    QWidget *openEditor(const QString &, const workbench::IResourceEditorInput &) override { return nullptr; }
    bool save(const workbench::EditorInputPtr &) override { return false; }
    workbench::EditorInputPtr saveAs(const workbench::EditorInputPtr &,
                                     const workbench::IResourceEditorInput &) override
    {
        return nullptr;
    }
};

QVariant runCmd(const QString &id, const QVariantMap &args)
{
    return commands::commandsRegistry().executeById(id, args);
}

QVariantMap markersArgs(const QByteArray &rule)
{
    QVariantMap seriesItem{{QStringLiteral("t"), QVariantList{0.0, 1.0, 2.0, 3.0, 4.0, 5.0}},
                           {QStringLiteral("v"), QVariantList{0.0, 0.1, 0.2, 3.0, 0.3, 0.4}}};
    return QVariantMap{{QStringLiteral("code"), QString::fromUtf8(rule)},
                       {QStringLiteral("series"), QVariantMap{{QStringLiteral("v"), seriesItem}}}};
}

const QByteArray kSpikeRule = R"LUA(
    local s = series("v")
    for i = 1, s:size() - 1 do
      local a = s:at(i - 1)
      local b = s:at(i)
      if math.abs(b.v - a.v) > 0.8 then
        createPointMarker(b.t, b.v, {label="spike", severity="error"})
      end
    end
)LUA";

} // namespace

TEST_CASE("script rule: plot.markers.set 注册、执行与撤销")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    const bool beforeMarkers = commands::commandsRegistry().hasHandler(QStringLiteral("plot.markers.set"));
    const bool beforeTransform = commands::commandsRegistry().hasHandler(QStringLiteral("script.transform.eval"));

    auto collection = std::make_shared<instantiation::ServiceCollection>();
    instantiation::InstantiationService services(collection);
    {
        ScriptRuleContribution contribution(services.accessor());

        REQUIRE(commands::commandsRegistry().hasHandler(QStringLiteral("plot.markers.set")));
        REQUIRE(commands::commandsRegistry().hasHandler(QStringLiteral("script.transform.eval")));

        // Luau 规则端到端：spike 规则扫序列产出 2 条带值错误标记（上升沿 t=3、回落沿 t=4）。
        const QVariant r = runCmd(QStringLiteral("plot.markers.set"), markersArgs(kSpikeRule));
        const QVariantMap rm = r.toMap();
        REQUIRE(rm.value(QStringLiteral("ok"), false).toBool());
        CHECK(rm.value(QStringLiteral("count")).toInt() == 2);
        const QVariantList markers = rm.value(QStringLiteral("markers")).toList();
        REQUIRE(markers.size() == 2);
        const QJsonObject m = QJsonObject::fromVariantMap(markers.first().toMap());
        CHECK(m.value(QStringLiteral("label")).toString() == QStringLiteral("spike"));
        CHECK(m.value(QStringLiteral("tStart")).toDouble() == doctest::Approx(3.0));
        CHECK(QJsonObject::fromVariantMap(markers.last().toMap()).value(QStringLiteral("tStart")).toDouble() ==
              doctest::Approx(4.0));

        // 缺 code / 缺 series / 规则语法错误：明确失败不崩。
        CHECK(!runCmd(QStringLiteral("plot.markers.set"), {}).toMap().value(QStringLiteral("ok"), false).toBool());
        QVariantMap noSeries = markersArgs(kSpikeRule);
        noSeries.remove(QStringLiteral("series"));
        CHECK(
            !runCmd(QStringLiteral("plot.markers.set"), noSeries).toMap().value(QStringLiteral("ok"), false).toBool());
        const QVariant bad = runCmd(QStringLiteral("plot.markers.set"), markersArgs(QByteArray("function ??? end")));
        CHECK(!bad.toMap().value(QStringLiteral("ok"), false).toBool());
        CHECK(!bad.toMap().value(QStringLiteral("error")).toString().isEmpty());
    }

    // 撤销后命令面不在。
    CHECK(commands::commandsRegistry().hasHandler(QStringLiteral("plot.markers.set")) == beforeMarkers);
    CHECK(commands::commandsRegistry().hasHandler(QStringLiteral("script.transform.eval")) == beforeTransform);
}

TEST_CASE("script rule: script.transform.eval 的 Lua 求值三形态")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    auto collection = std::make_shared<instantiation::ServiceCollection>();
    instantiation::InstantiationService services(collection);
    ScriptRuleContribution contribution(services.accessor());

    const QVariantList t{0.0, 1.0, 2.0};
    const QVariantList v{1.0, 2.0, 3.0};

    // --- 1. luaSource：transform(x, ctx) 函数形态 ---
    QVariantMap args{{QStringLiteral("t"), t}, {QStringLiteral("v"), v}};
    args.insert(
        QStringLiteral("request"),
        QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("lua.gain")},
                    {QStringLiteral("kind"), QStringLiteral("lua")},
                    {QStringLiteral("luaSource"), QStringLiteral("function transform(x, ctx) return x * 2 end")}});
    const QVariant r1 = runCmd(QStringLiteral("script.transform.eval"), args);
    const QVariantMap rm1 = r1.toMap();
    REQUIRE(rm1.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm1.value(QStringLiteral("count")).toInt() == 3);
    CHECK(rm1.value(QStringLiteral("v")).toList().at(1).toDouble() == doctest::Approx(4.0));

    // --- 2. 表达式兼容形态：源码即表达式（x 全局）---
    QVariantMap args2{{QStringLiteral("t"), t}, {QStringLiteral("v"), v}};
    args2.insert(QStringLiteral("request"), QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("lua.inline")},
                                                        {QStringLiteral("kind"), QStringLiteral("lua")},
                                                        {QStringLiteral("luaSource"), QStringLiteral("x * 2 + 1")}});
    const QVariantMap rm2 = runCmd(QStringLiteral("script.transform.eval"), args2).toMap();
    REQUIRE(rm2.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm2.value(QStringLiteral("v")).toList().at(2).toDouble() == doctest::Approx(7.0));

    // --- 3. scriptId：经脚本库文件解析（opsDir 参数），文件缺失 → 快照兜底 ---
    QTemporaryDir ops;
    const QVariantMap args3{
        {QStringLiteral("t"), t},
        {QStringLiteral("v"), v},
        {QStringLiteral("opsDir"), ops.path()},
        {QStringLiteral("request"), QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("lua.file")},
                                                {QStringLiteral("kind"), QStringLiteral("lua")},
                                                {QStringLiteral("scriptId"), QStringLiteral("file")},
                                                {QStringLiteral("luaSource"), QString()}}}};
    // 文件缺失 → 快照兜底。
    QVariantMap args3b = args3;
    args3b.insert(QStringLiteral("snapshot"), QStringLiteral("x + 100"));
    const QVariantMap rm3 = runCmd(QStringLiteral("script.transform.eval"), args3b).toMap();
    REQUIRE(rm3.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm3.value(QStringLiteral("v")).toList().at(0).toDouble() == doctest::Approx(101.0));

    // --- 4. 非 Lua 类型：明确报错（Rust 求值待接）---
    QVariantMap args4{{QStringLiteral("t"), t}, {QStringLiteral("v"), v}};
    args4.insert(QStringLiteral("request"),
                 QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("builtin.scale")},
                             {QStringLiteral("kind"), QStringLiteral("builtin")}});
    const QVariantMap rm4 = runCmd(QStringLiteral("script.transform.eval"), args4).toMap();
    CHECK(!rm4.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm4.value(QStringLiteral("error")).toString().contains(QStringLiteral("待接")));
}

TEST_CASE("script rule: scriptId 经脚本库文件优先（文件存在时不用快照）")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    auto collection = std::make_shared<instantiation::ServiceCollection>();
    instantiation::InstantiationService services(collection);
    ScriptRuleContribution contribution(services.accessor());

    // 先把脚本写进 opsDir（save 走 LuaScriptLibrary，与命令同一解析路径）。
    QTemporaryDir ops;
    uischema::TransformRegistry registry;
    script::LuaScriptLibrary lib(registry, ops.path());
    const auto saved = lib.save(QStringLiteral("double"), QByteArray("function transform(x, ctx) return x * 2 end\n"));
    REQUIRE(saved.ok());

    const QVariantMap args{
        {QStringLiteral("t"), QVariantList{5.0}},
        {QStringLiteral("v"), QVariantList{3.0}},
        {QStringLiteral("opsDir"), ops.path()},
        {QStringLiteral("request"), QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("lua.double")},
                                                {QStringLiteral("kind"), QStringLiteral("lua")},
                                                {QStringLiteral("scriptId"), QStringLiteral("double")},
                                                {QStringLiteral("snapshot"), QStringLiteral("x + 1")}}}};
    const QVariantMap rm = runCmd(QStringLiteral("script.transform.eval"), args).toMap();
    REQUIRE(rm.value(QStringLiteral("ok"), false).toBool());
    // 文件优先：x*2（=6）而非快照 x+1（=4）。
    CHECK(rm.value(QStringLiteral("v")).toList().at(0).toDouble() == doctest::Approx(6.0));
}

TEST_CASE("script rule: data.series 命中变换配方经命令总线应用（dataload 接线端到端）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "script_rule_commands_test";
    static char *argv[] = {arg0};
    QCoreApplication app(argc, argv);

    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));

    // 真实 CSV 经摄取链落库：dataset→source 映射由生产路径建立（data.series 的
    // transform 配方按 origin+table+column 定位，独立 addSource 不建映射）。
#ifndef PS_TEST_FIXTURE_DIR
#define PS_TEST_FIXTURE_DIR "../tests/fixture"
#endif
    const QString fixture = QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QStringLiteral("/demo_flight.csv");
    const auto loaded = service.orchestrator().openFile(fixture, QStringList{QStringLiteral("csv")});
    REQUIRE(loaded.ok());
    const int dsId = loaded.value();
    const dataengine::Dataset *ds = models.getModel(dsId);
    REQUIRE(ds != nullptr);

    // 取一条有数据的 table.column。
    QString table, column;
    for (const QString &tname : ds->tableNames())
    {
        const auto *t = ds->table(tname);
        if (t && t->rows > 0 && !t->columns.isEmpty())
        {
            table = tname;
            column = t->columns.first().name;
            break;
        }
    }
    REQUIRE(!table.isEmpty());
    REQUIRE(!column.isEmpty());

    // 数据命令与脚本规则命令面同注册：dataload 的 data.series 经命令总线调 script.transform.eval。
    contrib::data::DataExplorerContribution contribution(accessor);
    ScriptRuleContribution ruleContribution(accessor);

    auto run = [&](const QString &cmd, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(cmd);
        REQUIRE_MESSAGE(c.has_value(), "command not registered: ", cmd.toStdString());
        return c->handler(accessor, args);
    };

    // 基线：无配方时的原始 v（变换作用于值列，时间列不变）。
    QVariantMap seriesArgs;
    seriesArgs.insert(QStringLiteral("dataset"), dsId);
    seriesArgs.insert(QStringLiteral("table"), table);
    seriesArgs.insert(QStringLiteral("column"), column);
    const QVariantList rawV =
        run(QStringLiteral("data.series"), seriesArgs).toMap().value(QStringLiteral("v")).toList();
    REQUIRE(rawV.size() > 0);

    // 未带 origin：resolveOrigin 经 dataset→source 映射推导（生产路径）。
    QVariantMap tfArgs;
    tfArgs.insert(QStringLiteral("dataset"), dsId);
    tfArgs.insert(QStringLiteral("table"), table);
    tfArgs.insert(QStringLiteral("column"), column);
    tfArgs.insert(
        QStringLiteral("transform"),
        QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("lua.x10")},
                    {QStringLiteral("kind"), QStringLiteral("lua")},
                    {QStringLiteral("luaSource"), QStringLiteral("function transform(x, ctx) return x * 10 end")}});
    CHECK(run(QStringLiteral("data.transform.set"), tfArgs).toMap().value(QStringLiteral("ok"), false).toBool());

    // data.series 命中配方：v 经 scripting 求值放大 10 倍，transformApplied=true。
    const QVariantMap rm = run(QStringLiteral("data.series"), seriesArgs).toMap();
    REQUIRE(rm.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm.value(QStringLiteral("transform")).toString() == QStringLiteral("lua.x10"));
    CHECK(rm.value(QStringLiteral("transformApplied"), false).toBool());
    const QVariantList vs = rm.value(QStringLiteral("v")).toList();
    REQUIRE(vs.size() == rawV.size());
    CHECK(vs.at(0).toDouble() == doctest::Approx(rawV.at(0).toDouble() * 10.0));

    // scripting 命令面撤销（工作台最小闭包形态）：优雅降级，原样返回 + transformApplied=false。
    ruleContribution.dispose();
    const QVariantMap rm2 = run(QStringLiteral("data.series"), seriesArgs).toMap();
    REQUIRE(rm2.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm2.value(QStringLiteral("transform")).toString() == QStringLiteral("lua.x10"));
    CHECK(!rm2.value(QStringLiteral("transformApplied"), true).toBool());
    const QVariantList vs2 = rm2.value(QStringLiteral("v")).toList();
    REQUIRE(vs2.size() == rawV.size());
    CHECK(vs2.at(0).toDouble() == doctest::Approx(rawV.at(0).toDouble()));

    // Rust 路径（expression）：内核本地求值，不依赖 scripting 命令面（scripting 已撤销）。
    tfArgs.insert(QStringLiteral("transform"),
                  QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("expression")},
                              {QStringLiteral("kind"), QStringLiteral("expression")},
                              {QStringLiteral("expression"), QStringLiteral("x*2+1")}});
    CHECK(run(QStringLiteral("data.transform.set"), tfArgs).toMap().value(QStringLiteral("ok"), false).toBool());
    const QVariantMap rm3 = run(QStringLiteral("data.series"), seriesArgs).toMap();
    REQUIRE(rm3.value(QStringLiteral("ok"), false).toBool());
    CHECK(rm3.value(QStringLiteral("transformApplied"), false).toBool());
    const QVariantList vs3 = rm3.value(QStringLiteral("v")).toList();
    REQUIRE(vs3.size() == rawV.size());
    CHECK(vs3.at(0).toDouble() == doctest::Approx(rawV.at(0).toDouble() * 2.0 + 1.0));

    contribution.dispose();
}
