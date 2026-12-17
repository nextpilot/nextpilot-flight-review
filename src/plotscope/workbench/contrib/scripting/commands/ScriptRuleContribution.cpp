#include "ScriptRuleContribution.h"

#include "engines/LuaEngine.h"
#include "engines/MarkerEngine.h"
#include "catalog/LuaScriptLibrary.h"

#include "Transform.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts

namespace nextpilot::plotscope::contrib::scripting {

namespace {

using nextpilot::plotscope::script::LuaScriptLibrary;
using nextpilot::plotscope::script::LuaTransform;
using nextpilot::plotscope::script::MarkerEngine;
using nextpilot::plotscope::script::MarkerSeries;
using nextpilot::plotscope::script::MarkerSeriesProvider;
using nextpilot::plotscope::uischema::TransformKind;
using nextpilot::plotscope::uischema::TransformRegistry;
using nextpilot::plotscope::uischema::TransformRequest;

QVariantList toVariantList(const QVector<double> &values)
{
    QVariantList out;
    out.reserve(values.size());
    for (const double v : values)
        out.append(v);
    return out;
}

QVector<double> toDoubleVector(const QVariantList &values)
{
    QVector<double> out;
    out.reserve(values.size());
    for (const QVariant &v : values)
        out.append(v.toDouble());
    return out;
}

// plot.markers.set：Luau 规则源码 + 命令参数携带的序列 → 标记 JSON。
QVariant executeMarkersSet(const instantiation::ServicesAccessor &, const QVariantMap &args)
{
    const QByteArray code = args.value(QStringLiteral("code")).toString().toUtf8();
    if (code.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("缺少 code（Luau 规则源码）")}};
    const QVariantMap seriesMap = args.value(QStringLiteral("series")).toMap();
    if (seriesMap.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("缺少 series（{名:{t,v}}）")}};

    // 序列数据随命令参数过总线：拷进共享存储，get 回调返回指针（引擎只读）。
    const auto storage = std::make_shared<QVector<MarkerSeries>>();
    storage->reserve(seriesMap.size());
    for (auto it = seriesMap.constBegin(); it != seriesMap.constEnd(); ++it)
    {
        const QVariantMap item = it.value().toMap();
        MarkerSeries s;
        s.name = it.key();
        s.time = toDoubleVector(item.value(QStringLiteral("t")).toList());
        s.value = toDoubleVector(item.value(QStringLiteral("v")).toList());
        storage->append(std::move(s));
    }
    MarkerSeriesProvider provider;
    provider.names = seriesMap.keys();
    provider.get = [storage](const QString &name) -> const MarkerSeries * {
        for (const MarkerSeries &s : *storage)
            if (s.name == name)
                return &s;
        return nullptr;
    };

    const MarkerEngine engine;
    const auto r = engine.run(code, provider);
    if (!r.ok())
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), r.error().message}};
    return QVariantMap{{QStringLiteral("ok"), true},
                       {QStringLiteral("count"), r.value().size()},
                       {QStringLiteral("markers"), nextpilot::plotscope::script::markersToJson(r.value())}};
}

// script.transform.eval：TransformRequest JSON + 序列 → Lua 求值后的 v。
// 源码解析：luaSource 直用；scriptId 经脚本库（opsDir = 参数或 PLOTSCOPE_SCRIPT_OPS，
// 缺省空则快照兜底）。Expression/Builtin 的 Rust 求值待接，返回明确错误。
QVariant executeTransformEval(const instantiation::ServicesAccessor &, const QVariantMap &args)
{
    QJsonObject reqObj = QJsonObject::fromVariantMap(args.value(QStringLiteral("request")).toMap());
    if (reqObj.isEmpty())
    {
        // 兼容扁平参数：luaSource/snapshot/scriptId 直接铺在 args 上。
        for (const QString &key : {QStringLiteral("descriptorId"), QStringLiteral("kind"), QStringLiteral("expression"),
                                   QStringLiteral("luaSource"), QStringLiteral("scriptId"), QStringLiteral("params")})
        {
            if (args.contains(key))
                reqObj.insert(key, QJsonValue::fromVariant(args.value(key)));
        }
    }
    const TransformRequest req = TransformRequest::fromJson(reqObj);

    if (req.kind != TransformKind::Lua)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"),
                            QStringLiteral("仅支持 Lua 路径变换（kind=lua）；Expression/Builtin 的 Rust 求值待接")}};

    QString source = req.luaSource;
    if (source.isEmpty())
    {
        const QString opsDir = !args.value(QStringLiteral("opsDir")).toString().isEmpty()
                                   ? args.value(QStringLiteral("opsDir")).toString()
                                   : qEnvironmentVariable("PLOTSCOPE_SCRIPT_OPS");
        TransformRegistry registry; // 局部注册表：求值只需源码解析，describe 注册不外泄
        const LuaScriptLibrary lib(registry, opsDir);
        const QString snapshot = args.value(QStringLiteral("snapshot")).toString();
        source = QString::fromUtf8(lib.resolveSource(req.scriptId, snapshot));
    }
    if (source.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"),
                            QStringLiteral("缺少 Lua 源码（request.luaSource / scriptId+snapshot 均未提供）")}};

    const LuaTransform xf(source.toUtf8(), req.params);
    if (!xf.valid())
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), xf.error()}};

    const QVector<double> t = toDoubleVector(args.value(QStringLiteral("t")).toList());
    QVector<double> v = toDoubleVector(args.value(QStringLiteral("v")).toList());
    QVector<double> out;
    QString err;
    if (!xf.evalSeries(t, v, &out, &err))
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    return QVariantMap{
        {QStringLiteral("ok"), true}, {QStringLiteral("count"), out.size()}, {QStringLiteral("v"), toVariantList(out)}};
}

} // namespace

ScriptRuleContribution::ScriptRuleContribution(const ServicesAccessor &)
{
    using namespace nextpilot::plotscope;
    auto reg = [](const char *id, commands::ICommandHandler handler) {
        return commands::commandsRegistry().registerCommand(QString::fromLatin1(id), std::move(handler));
    };
    if (auto token = reg("plot.markers.set", &executeMarkersSet))
        m_disposables.append(std::move(token));
    if (auto token = reg("script.transform.eval", &executeTransformEval))
        m_disposables.append(std::move(token));
    m_registered = !m_disposables.isEmpty();
}

ScriptRuleContribution::~ScriptRuleContribution() { unregister(); }

void ScriptRuleContribution::dispose() { unregister(); }

void ScriptRuleContribution::unregister()
{
    if (!m_registered)
        return;
    m_registered = false;
    // IDisposable 析构不触发撤销 lambda：逐个显式 dispose() 再清空。
    for (const auto &token : m_disposables)
        if (token)
            token->dispose();
    m_disposables.clear();
}

} // namespace nextpilot::plotscope::contrib::scripting

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
// BlockStartup = Starting：headless --script 的 Starting 阶段实例化即可达。
struct ScriptRuleContributionRegistrar
{
    ScriptRuleContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.scriptRule"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::scripting::ScriptRuleContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const ScriptRuleContributionRegistrar g_scriptRuleContributionRegistered;

} // namespace
