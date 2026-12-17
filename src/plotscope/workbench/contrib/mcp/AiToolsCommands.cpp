#include "AiToolsCommands.h"

#include "platform/commands/common/commands.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QVariant>
#include <QVariantMap>

namespace nextpilot::plotscope::mcp {

namespace {

struct ToolDef
{
    const char *name;
    const char *description;
    const char *op;         // 转发的 command id
    const char *paramsJson; // [{name,type,required,description}, ...]
};

// 工具目录：PJ4 工具名 → headless command id。不重写业务逻辑，只做白名单门面。
const ToolDef kTools[] = {
    {"get_status", "查询应用当前状态（数据集数、源数、活动画布、模块列表）", "ai.status", "[]"},
    {"open_file", "加载一个本地数据文件（csv/ulog）成为数据源", "data.load",
     "[{\"name\":\"path\",\"type\":\"string\",\"required\":true,\"description\":\"文件路径\"},"
     "{\"name\":\"format\",\"type\":\"string\",\"required\":false,\"description\":\"格式，缺省自动探测\"}]"},
    {"reload_file", "按源 id 重新加载数据源", "data.reload",
     "[{\"name\":\"id\",\"type\":\"int\",\"required\":true,\"description\":\"数据源 id\"}]"},
    {"unload_file", "移除一个数据源及其产出的数据集", "data.remove",
     "[{\"name\":\"id\",\"type\":\"int\",\"required\":true,\"description\":\"数据源 id\"}]"},
    {"add_script_series", "用 Lua 变换/脚本表达式生成一条只读派生序列", "data.derive",
     "[{\"name\":\"dataset\",\"type\":\"int\",\"required\":true,\"description\":\"数据集 id\"},"
     "{\"name\":\"table\",\"type\":\"string\",\"required\":true,\"description\":\"表名\"},"
     "{\"name\":\"column\",\"type\":\"string\",\"required\":true,\"description\":\"列名\"},"
     "{\"name\":\"transform\",\"type\":\"object\",\"required\":true,\"description\":\"变换请求 JSON\"}]"},
    {"add_filter", "对一条通道应用有状态 Lua 过滤器", "data.filter",
     "[{\"name\":\"dataset\",\"type\":\"int\",\"required\":true,\"description\":\"数据集 id\"},"
     "{\"name\":\"table\",\"type\":\"string\",\"required\":true,\"description\":\"表名\"},"
     "{\"name\":\"column\",\"type\":\"string\",\"required\":true,\"description\":\"列名\"},"
     "{\"name\":\"filter\",\"type\":\"string\",\"required\":true,\"description\":\"过滤器 id\"},"
     "{\"name\":\"params\",\"type\":\"object\",\"required\":false,\"description\":\"过滤器参数\"}]"},
    {"add_marker", "运行 Luau Marker 规则，在画布上生成标记", "data.marker",
     "[{\"name\":\"dataset\",\"type\":\"int\",\"required\":true,\"description\":\"数据集 id\"},"
     "{\"name\":\"table\",\"type\":\"string\",\"required\":true,\"description\":\"表名\"},"
     "{\"name\":\"column\",\"type\":\"string\",\"required\":true,\"description\":\"列名\"},"
     "{\"name\":\"code\",\"type\":\"string\",\"required\":true,\"description\":\"Luau 规则源码\"}]"},
    {"export_series", "导出通道数据为 CSV", "data.export",
     "[{\"name\":\"dataset\",\"type\":\"int\",\"required\":true,\"description\":\"数据集 id\"},"
     "{\"name\":\"table\",\"type\":\"string\",\"required\":true,\"description\":\"表名\"},"
     "{\"name\":\"column\",\"type\":\"string\",\"required\":true,\"description\":\"列名\"},"
     "{\"name\":\"path\",\"type\":\"string\",\"required\":true,\"description\":\"输出路径\"}]"},
    {"read_series", "读取一条通道的 t/v 数值序列（脚本/代理数据出口）", "data.series",
     "[{\"name\":\"dataset\",\"type\":\"int\",\"required\":false,\"description\":\"数据集 id，缺省取唯一数据集\"},"
     "{\"name\":\"table\",\"type\":\"string\",\"required\":false,\"description\":\"表名，缺省取唯一表\"},"
     "{\"name\":\"column\",\"type\":\"string\",\"required\":true,\"description\":\"列名\"},"
     "{\"name\":\"limit\",\"type\":\"int\",\"required\":false,\"description\":\"最大样本数，缺省 4096\"}]"},
    {"script_run", "执行一段 Lua 脚本（app 全局可操作宿主）", "script.run",
     "[{\"name\":\"source\",\"type\":\"string\",\"required\":true,\"description\":\"Lua 源码\"},"
     "{\"name\":\"path\",\"type\":\"string\",\"required\":false,\"description\":\"脚本文件路径\"}]"},
    {"screenshot", "导出当前活动画布为 PNG", "plot.export.png",
     "[{\"name\":\"path\",\"type\":\"string\",\"required\":true,\"description\":\"输出 png 路径\"}]"},
};

QJsonArray buildCatalog()
{
    QJsonArray out;
    for (const ToolDef &t : kTools)
    {
        QJsonObject o;
        o[QStringLiteral("name")] = QString::fromUtf8(t.name);
        o[QStringLiteral("description")] = QString::fromUtf8(t.description);
        o[QStringLiteral("op")] = QString::fromUtf8(t.op);
        o[QStringLiteral("parameters")] = QJsonDocument::fromJson(QByteArray(t.paramsJson)).array();
        out.append(o);
    }
    return out;
}

// 失败响应：invalid QVariant（对位 Promise.reject）——Lua app.call / MCP bridge 都按此判定。
// 诊断消息走 execution 的 QString* 出口，这里只返回无效值，不重复承载。
QVariant fail() { return QVariant(); }

QString findOp(const QString &tool)
{
    for (const ToolDef &t : kTools)
        if (tool == QString::fromUtf8(t.name))
            return QString::fromUtf8(t.op);
    return {};
}

} // namespace

const QJsonArray &toolCatalogJson()
{
    static const QJsonArray catalog = buildCatalog();
    return catalog;
}

QList<std::shared_ptr<base::IDisposable>> registerAiToolCommands(commands::CommandsRegistry &registry)
{
    QList<std::shared_ptr<base::IDisposable>> tokens;

    // ai.tools.list：返回工具目录 + 已注册命令 id 列表（供 Lua 脚本/MCP 动态发现能力）。
    tokens.append(std::shared_ptr<base::IDisposable>(
        registry
            .registerCommand(QStringLiteral("ai.tools.list"),
                             [](const QVariantMap &) -> QVariant {
                                 QStringList registered;
                                 const auto catalog = toolCatalogJson();
                                 for (const QJsonValue &v : catalog)
                                     registered.append(v.toObject().value(QStringLiteral("op")).toString());
                                 registered.removeDuplicates();
                                 registered.sort();
                                 return QVariantMap{{QStringLiteral("tools"), catalog.toVariantList()},
                                                    {QStringLiteral("count"), catalog.size()},
                                                    {QStringLiteral("registeredOps"), registered}};
                             })
            .release()));

    // ai.tool.call：白名单门面，只转发到工具目录里的 command id，杜绝任意 op 透传。
    tokens.append(std::shared_ptr<base::IDisposable>(
        registry
            .registerCommand(QStringLiteral("ai.tool.call"),
                             [&registry](const QVariantMap &args) -> QVariant {
                                 const QString tool = args.value(QStringLiteral("tool")).toString();
                                 if (tool.isEmpty())
                                     return fail();
                                 const QString op = findOp(tool);
                                 if (op.isEmpty())
                                     return fail();

                                 QVariantMap targetArgs;
                                 const QVariant av = args.value(QStringLiteral("args"));
                                 if (av.typeId() == QMetaType::QString)
                                 {
                                     const QJsonObject ao = QJsonDocument::fromJson(av.toString().toUtf8()).object();
                                     targetArgs = ao.toVariantMap();
                                 }
                                 else if (av.isValid() && !av.toMap().isEmpty())
                                     targetArgs = av.toMap();

                                 const QVariant result = registry.executeById(op, targetArgs, nullptr);
                                 if (!result.isValid())
                                     return fail();
                                 return QVariantMap{{QStringLiteral("tool"), tool},
                                                    {QStringLiteral("op"), op},
                                                    {QStringLiteral("result"), result}};
                             })
            .release()));

    // ai.status：应用状态快照，聚合 data.state（纯门面，无业务）。
    tokens.append(std::shared_ptr<base::IDisposable>(
        registry
            .registerCommand(QStringLiteral("ai.status"),
                             [&registry](const QVariantMap &) -> QVariant {
                                 const QVariant state = registry.executeById(QStringLiteral("data.state"), {}, nullptr);
                                 if (!state.isValid())
                                     return fail();
                                 return QVariantMap{{QStringLiteral("status"), state}};
                             })
            .release()));

    return tokens;
}

} // namespace nextpilot::plotscope::mcp
