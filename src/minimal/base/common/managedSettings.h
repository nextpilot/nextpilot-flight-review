#pragma once

// 对位 VSCode `src/vs/base/common/managedSettings.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IExtraKnownMarketplaceEntry`（:11）、`IExtraKnownMarketplaceConfigValue`（:16）、
// `ExtraKnownMarketplacesConfigDict`（:21）、`IStrictMarketplaceSource`（:31）与
// `extraKnownMarketplacesToConfigDict`（:52），以及模块私有的 `isUnsafeMarketplaceKey`（:82）。
//
// 语言映射：
//   - 联合类型 `{source:'github', repo, ref?} | {source:'git', url, ref?}` 的内层 source 对象
//     在基准没有具名类型，承载为 `std::map<QString, QString>`（字段值全是字符串），不另造结构体名。
//   - `readonly (string | IExtraKnownMarketplaceEntry)[] | undefined` →
//     `std::optional<std::vector<std::variant<QString, IExtraKnownMarketplaceEntry>>>`。
//   - `readonly` 成员按普通成员承载；`key?: T` → `std::optional<T>`；
//     `Readonly<Record<string, string>>` → `std::map<QString, QString>`。
//   - JSON 内建（基准 `JSON.stringify`）→ 按基准键序手工拼装紧凑 JSON 并做 JSON 字符串转义
//     （`QJsonObject` 按字母序存储，无法保留对象字面量的键序）。
//   - 基准的 `__proto__` / `constructor` / `prototype` 键过滤是为 JS 原型链防护：
//     C++ 的 `std::map` 无原型链，防护按“保持基准行为一致”的语义保留（同样跳过这些键）。

#include <QChar>
#include <QString>

#include <map>
#include <optional>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 managedSettings.ts:11 IExtraKnownMarketplaceEntry。
struct IExtraKnownMarketplaceEntry
{
    QString name;
    std::optional<bool> autoUpdate;
    std::map<QString, QString> source; // { source: 'github' | 'git', repo | url, ref? }
};

// 对位 managedSettings.ts:16 IExtraKnownMarketplaceConfigValue。
struct IExtraKnownMarketplaceConfigValue
{
    QString source;
    bool autoUpdate = false;
};

// 对位 managedSettings.ts:21 ExtraKnownMarketplacesConfigDict = Record<string, string>。
using ExtraKnownMarketplacesConfigDict = std::map<QString, QString>;

// 对位 managedSettings.ts:27 IStrictMarketplaceSource。
struct IStrictMarketplaceSource
{
    QString source; // 'github' | 'git' | 'url' | 'npm' | 'file' | 'directory' | 'hostPattern' | 'pathPattern'
    std::optional<QString> repo;
    std::optional<QString> url;
    std::optional<QString> ref;
    std::optional<QString> path;
    std::optional<QString> package;
    std::optional<QString> hostPattern;
    std::optional<QString> pathPattern;
    std::optional<std::map<QString, QString>> headers;
};

namespace {

// 对位 managedSettings.ts:82 isUnsafeMarketplaceKey：用作对象键会污染原型链的名字。
bool isUnsafeMarketplaceKey(const QString &key)
{
    return key == QStringLiteral("__proto__") || key == QStringLiteral("constructor") ||
           key == QStringLiteral("prototype");
}

// 取 map 字段；缺失即基准的 undefined。
std::optional<QString> fieldOf(const std::map<QString, QString> &fields, const QString &key)
{
    const auto found = fields.find(key);
    if (found == fields.end())
    {
        return std::nullopt;
    }
    return found->second;
}

} // namespace

// 对位 managedSettings.ts:55 extraKnownMarketplacesToConfigDict(entries)：
// 把企业托管的 marketplace 列表折叠成 `chat.plugins.extraMarketplaces` 策略字典。
inline std::optional<ExtraKnownMarketplacesConfigDict> extraKnownMarketplacesToConfigDict(
    const std::optional<std::vector<std::variant<QString, IExtraKnownMarketplaceEntry>>> &entries)
{
    if (!entries || entries->empty())
    {
        return std::nullopt;
    }

    ExtraKnownMarketplacesConfigDict obj;
    for (const auto &entry : *entries)
    {
        if (std::holds_alternative<QString>(entry))
        {
            // 纯字符串项（策略 schema 允许但无名）：键与值都用该字符串，保证往返不丢。
            const QString plain = std::get<QString>(entry);
            if (isUnsafeMarketplaceKey(plain))
            {
                continue;
            }
            obj[plain] = plain;
            continue;
        }

        const IExtraKnownMarketplaceEntry &marketplace = std::get<IExtraKnownMarketplaceEntry>(entry);
        if (isUnsafeMarketplaceKey(marketplace.name))
        {
            continue;
        }

        const auto sourceKind = fieldOf(marketplace.source, QStringLiteral("source"));
        const auto base = sourceKind && *sourceKind == QStringLiteral("github")
                              ? fieldOf(marketplace.source, QStringLiteral("repo"))
                              : fieldOf(marketplace.source, QStringLiteral("url"));
        QString source = base.value_or(QString());
        const auto ref = fieldOf(marketplace.source, QStringLiteral("ref"));
        if (ref)
        {
            source = QStringLiteral("%1#%2").arg(source, *ref);
        }

        if (!marketplace.autoUpdate)
        {
            obj[marketplace.name] = source;
        }
        else
        {
            // 显式 override：JSON 编码 IExtraKnownMarketplaceConfigValue。
            // 基准 `JSON.stringify({ source, autoUpdate })` 的键序即字面量顺序；QJsonObject 按字母序存储、
            // 无法保留插入顺序，故在此按基准键序手工拼装紧凑 JSON，字符串按 JSON 规则转义。
            IExtraKnownMarketplaceConfigValue value{source, *marketplace.autoUpdate};
            // JSON.stringify 的字符串转义等价处置。
            const auto escapeJson = [](const QString &text) {
                QString escaped;
                escaped.reserve(text.size() + 2);
                for (const QChar character : text)
                {
                    const ushort code = character.unicode();
                    switch (code)
                    {
                        case u'"': escaped += QStringLiteral("\\\""); break;
                        case u'\\': escaped += QStringLiteral("\\\\"); break;
                        case u'\b': escaped += QStringLiteral("\\b"); break;
                        case u'\f': escaped += QStringLiteral("\\f"); break;
                        case u'\n': escaped += QStringLiteral("\\n"); break;
                        case u'\r': escaped += QStringLiteral("\\r"); break;
                        case u'\t': escaped += QStringLiteral("\\t"); break;
                        default:
                            if (code < 0x20)
                            {
                                escaped += QStringLiteral("\\u%1").arg(code, 4, 16, QLatin1Char('0'));
                            }
                            else
                            {
                                escaped += character;
                            }
                            break;
                    }
                }
                return escaped;
            };
            obj[marketplace.name] =
                QStringLiteral("{\"source\":\"%1\",\"autoUpdate\":%2}")
                    .arg(escapeJson(value.source), value.autoUpdate ? QStringLiteral("true") : QStringLiteral("false"));
        }
    }
    return obj;
}

} // namespace nextpilot::plotscope::base
