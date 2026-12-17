#include "mcp_bridge.h"

#include "platform/commands/common/commands.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QVariant>
#include <QVariantMap>

namespace nextpilot::plotscope::mcp {

namespace {

// ai.tools.list 的参数描述（name/type/required/description）→ MCP inputSchema。
// 类型映射：string→string、int→integer、bool→boolean、number→double、其余→object。
QJsonObject buildInputSchema(const QVariantList &parameters)
{
    QJsonObject schema;
    schema[QStringLiteral("type")] = QStringLiteral("object");
    QJsonObject props;
    QJsonArray required;
    for (const QVariant &pv : parameters)
    {
        const QVariantMap p = pv.toMap();
        const QString name = p.value(QStringLiteral("name")).toString();
        if (name.isEmpty())
            continue;
        const QString type = p.value(QStringLiteral("type"), QStringLiteral("string")).toString();
        QString jsonType;
        if (type == QLatin1String("string") || type == QLatin1String("path"))
            jsonType = QStringLiteral("string");
        else if (type == QLatin1String("int") || type == QLatin1String("integer"))
            jsonType = QStringLiteral("integer");
        else if (type == QLatin1String("bool") || type == QLatin1String("boolean"))
            jsonType = QStringLiteral("boolean");
        else if (type == QLatin1String("number") || type == QLatin1String("double") || type == QLatin1String("float"))
            jsonType = QStringLiteral("number");
        else
            jsonType = QStringLiteral("object");
        QJsonObject prop;
        prop[QStringLiteral("type")] = jsonType;
        const QString desc = p.value(QStringLiteral("description")).toString();
        if (!desc.isEmpty())
            prop[QStringLiteral("description")] = desc;
        props[name] = prop;
        if (p.value(QStringLiteral("required"), false).toBool())
            required.append(name);
    }
    schema[QStringLiteral("properties")] = props;
    if (!required.isEmpty())
        schema[QStringLiteral("required")] = required;
    return schema;
}

QJsonObject resultResponse(const QJsonValue &id, const QJsonObject &result)
{
    QJsonObject resp;
    resp[QStringLiteral("jsonrpc")] = QStringLiteral("2.0");
    resp[QStringLiteral("id")] = id;
    resp[QStringLiteral("result")] = result;
    return resp;
}

// 统一走 headless command：invalid QVariant = 失败（对位 Promise.reject）。
QVariant executeCommand(commands::ICommandService &commands, const QString &op, const QVariantMap &args,
                        QString *outError)
{
    const QVariant out = commands.executeCommand(op, args);
    if (!out.isValid())
    {
        if (outError)
            *outError = QStringLiteral("命令执行失败: %1").arg(op);
        return QVariant();
    }
    return out;
}

} // namespace

QJsonObject errorResponse(const QJsonValue &id, int code, const QString &message)
{
    QJsonObject resp;
    resp[QStringLiteral("jsonrpc")] = QStringLiteral("2.0");
    resp[QStringLiteral("id")] = id;
    QJsonObject err;
    err[QStringLiteral("code")] = code;
    err[QStringLiteral("message")] = message;
    resp[QStringLiteral("error")] = err;
    return resp;
}

QJsonObject handleRequest(const QJsonObject &req, commands::ICommandService &commands)
{
    const QString method = req.value(QStringLiteral("method")).toString();
    const bool isNotification = !req.contains(QStringLiteral("id"));
    const QJsonValue id = req.value(QStringLiteral("id"));
    if (isNotification)
        return {};

    if (method == QLatin1String("initialize"))
    {
        QJsonObject info;
        info[QStringLiteral("name")] = QStringLiteral("plotscope");
        info[QStringLiteral("version")] = QStringLiteral("0.1.0");
        QJsonObject caps;
        caps[QStringLiteral("tools")] = QJsonObject{{QStringLiteral("listChanged"), false}};
        QJsonObject result;
        result[QStringLiteral("protocolVersion")] = QStringLiteral("2024-11-05");
        result[QStringLiteral("capabilities")] = caps;
        result[QStringLiteral("serverInfo")] = info;
        return resultResponse(id, result);
    }

    if (method == QLatin1String("ping"))
        return resultResponse(id, QJsonObject{});

    if (method == QLatin1String("tools/list"))
    {
        QString err;
        const QVariant out = executeCommand(commands, QStringLiteral("ai.tools.list"), {}, &err);
        if (!out.isValid())
            return errorResponse(id, -32603, err);
        const QVariantMap payload = out.toMap();
        QJsonArray tools;
        const QVariantList catalog = payload.value(QStringLiteral("tools")).toList();
        for (const QVariant &tv : catalog)
        {
            const QVariantMap t = tv.toMap();
            QJsonObject tool;
            tool[QStringLiteral("name")] = t.value(QStringLiteral("name")).toString();
            tool[QStringLiteral("description")] = t.value(QStringLiteral("description")).toString();
            tool[QStringLiteral("inputSchema")] = buildInputSchema(t.value(QStringLiteral("parameters")).toList());
            tools.append(tool);
        }
        return resultResponse(id, QJsonObject{{QStringLiteral("tools"), tools}});
    }

    if (method == QLatin1String("tools/call"))
    {
        const QJsonObject params = req.value(QStringLiteral("params")).toObject();
        const QString name = params.value(QStringLiteral("name")).toString();
        if (name.isEmpty())
            return errorResponse(id, -32602, QStringLiteral("tools/call 需要 name 参数"));
        QVariantMap callParams;
        callParams[QStringLiteral("tool")] = name;
        // MCP 参数打包进 args（ai.tool.call 接受 QVariantMap 或 JSON 字符串两种来路）。
        callParams[QStringLiteral("args")] = params.value(QStringLiteral("arguments")).toObject().toVariantMap();

        QString err;
        const QVariant out = executeCommand(commands, QStringLiteral("ai.tool.call"), callParams, &err);
        if (!out.isValid())
        {
            // 工具执行失败：MCP 语义是 result.isError 而非协议错误（代理能读到原因）。
            QJsonObject content;
            content[QStringLiteral("type")] = QStringLiteral("text");
            content[QStringLiteral("text")] = err;
            QJsonObject result;
            result[QStringLiteral("isError")] = true;
            result[QStringLiteral("content")] = QJsonArray{content};
            return resultResponse(id, result);
        }

        QJsonObject content;
        content[QStringLiteral("type")] = QStringLiteral("text");
        content[QStringLiteral("text")] =
            QString::fromUtf8(QJsonDocument::fromVariant(out).toJson(QJsonDocument::Compact));
        QJsonObject result;
        result[QStringLiteral("isError")] = false;
        result[QStringLiteral("content")] = QJsonArray{content};
        return resultResponse(id, result);
    }

    return errorResponse(id, -32601, QStringLiteral("method 未实现: %1").arg(method));
}

} // namespace nextpilot::plotscope::mcp
