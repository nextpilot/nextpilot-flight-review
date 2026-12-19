#pragma once

// 对位 VSCode `src/vs/base/common/dataTransfer.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IDataTransferFile`（:10）、`IDataTransferItem`、`createStringDataTransferItem`（:23）、
// `createFileDataTransferItem`（:32）、`IReadonlyVSDataTransfer`、`VSDataTransfer`、
// `matchesMimeType`（:141）、`UriList`（:170），以及模块私有的 `normalizeMimeType` 与
// `matchesMimeType_normalized`。
//
// 语言映射：
//   - `Uint8Array` → `QByteArray`；`Thenable<T>` → `std::function<T()>`（本仓无 promise 运行期，
//     异步取值以同步取值函数承载）；`value: unknown` → `QVariant`。
//   - `IDataTransferFile` / `IDataTransferItem` 是纯数据 + 函数字段的 interface（基准由对象字面量实现），
//     C++ 里没有匿名对象实现体，故落成“函数成员聚合 struct”：基准的方法同名为成员函数值，
//     构造点直接填充 lambdas，不另造实现类名。
//   - `IDataTransferItem.asFile(): IDataTransferFile | undefined` → `std::optional<IDataTransferFile>`。
//   - `VSDataTransfer` 的 `[Symbol.iterator]` 无 C++ 对应：内部遍历直接走 `_entries`，
//     对外只保留基准的 size / has / matches / get / append / replace / delete。
//   - `UriList = Object.freeze({ create, split, parse })` → 同名 struct 的静态方法（访问形态 `UriList::create`）。
//   - 模块私有的 `normalizeMimeType`（仅小写化）与 mime.h 的同名公开函数语义不同；同名两义在 C++ 单作用域会产生
//     重载歧义，故按“内联为 toLower() 调用”承载，不保留同名函数。

#include "base/common/arrays.h"
#include "base/common/buffer.h"
#include "base/common/uri.h"
#include "base/common/uuid.h"

#include <QByteArray>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// uri.ts 的 URI 承载在 foundation（uri.h），此处按基准的 `URI` 引用取用。
using foundation::URI;

// 对位 dataTransfer.ts:10 IDataTransferFile。
struct IDataTransferFile
{
    QString id;
    QString name;
    std::optional<URI> uri;
    std::function<QByteArray()> data;
};

// 对位 dataTransfer.ts:17 IDataTransferItem。
struct IDataTransferItem
{
    std::optional<QString> id;
    std::function<QString()> asString;
    std::function<std::optional<IDataTransferFile>()> asFile;
    QVariant value;
};

// 对位 dataTransfer.ts:23 createStringDataTransferItem(stringOrPromise, id?)。
inline IDataTransferItem createStringDataTransferItem(const QString &stringOrPromise,
                                                      const std::optional<QString> &id = std::nullopt)
{
    const QString value = stringOrPromise;
    return IDataTransferItem{id, [value]() { return value; }, []() { return std::optional<IDataTransferFile>(); },
                             QVariant(value)};
}

// 对位 dataTransfer.ts:32 createFileDataTransferItem(fileName, uri, data, id?)。
inline IDataTransferItem createFileDataTransferItem(const QString &fileName, const std::optional<URI> &uri,
                                                    std::function<QByteArray()> data,
                                                    const std::optional<QString> &id = std::nullopt)
{
    const IDataTransferFile file{generateUuid(), fileName, uri, std::move(data)};
    return IDataTransferItem{id, []() { return QString(); },
                             [file]() { return std::optional<IDataTransferFile>(file); }, QVariant()};
}

namespace {

// 对位 dataTransfer.ts:161 matchesMimeType_normalized。
bool matchesMimeType_normalized(const QString &normalizedPattern, const std::vector<QString> &normalizedMimeTypes)
{
    // 全通配
    if (normalizedPattern == QStringLiteral("*/*"))
    {
        return !normalizedMimeTypes.empty();
    }

    // 精确匹配
    for (const QString &mimeType : normalizedMimeTypes)
    {
        if (mimeType == normalizedPattern)
        {
            return true;
        }
    }

    // 通配，如 `image/*`
    static const QRegularExpression wildcardPattern(QStringLiteral("^([a-z]+)/([a-z]+|\\*)$"),
                                                    QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch wildcard = wildcardPattern.match(normalizedPattern);
    if (!wildcard.hasMatch())
    {
        return false;
    }

    const QString type = wildcard.captured(1);
    const QString subtype = wildcard.captured(2);
    if (subtype == QStringLiteral("*"))
    {
        for (const QString &mimeType : normalizedMimeTypes)
        {
            if (mimeType.startsWith(type + QStringLiteral("/")))
            {
                return true;
            }
        }
    }

    return false;
}

} // namespace

// 对位 dataTransfer.ts:155 matchesMimeType(pattern, mimeTypes)。
inline bool matchesMimeType(const QString &pattern, const std::vector<QString> &mimeTypes)
{
    std::vector<QString> normalized;
    normalized.reserve(mimeTypes.size());
    for (const QString &mimeType : mimeTypes)
    {
        normalized.push_back(mimeType.toLower());
    }
    return matchesMimeType_normalized(pattern.toLower(), normalized);
}

// 对位 dataTransfer.ts:44 IReadonlyVSDataTransfer（只读视图接口）。
class IReadonlyVSDataTransfer
{
public:
    virtual ~IReadonlyVSDataTransfer() = default;

    virtual int size() const = 0;
    virtual bool has(const QString &mimeType) const = 0;
    virtual bool matches(const QString &pattern) const = 0;
    virtual std::optional<IDataTransferItem> get(const QString &mimeType) const = 0;
};

// 对位 dataTransfer.ts:74 VSDataTransfer。
class VSDataTransfer final : public IReadonlyVSDataTransfer
{
public:
    int size() const override { return static_cast<int>(m_entries.size()); }

    bool has(const QString &mimeType) const override { return m_entries.find(toKey(mimeType)) != m_entries.end(); }

    bool matches(const QString &pattern) const override
    {
        std::vector<QString> mimes;
        mimes.reserve(m_entries.size() + 1);
        for (const auto &entry : m_entries)
        {
            mimes.push_back(entry.first);
        }

        bool hasFile = false;
        for (const auto &entry : m_entries)
        {
            for (const IDataTransferItem &item : entry.second)
            {
                if (item.asFile && item.asFile().has_value())
                {
                    hasFile = true;
                    break;
                }
            }
        }
        if (hasFile)
        {
            mimes.push_back(QStringLiteral("files"));
        }

        return matchesMimeType_normalized(pattern.toLower(), mimes);
    }

    std::optional<IDataTransferItem> get(const QString &mimeType) const override
    {
        const auto found = m_entries.find(toKey(mimeType));
        if (found == m_entries.end() || found->second.empty())
        {
            return std::nullopt;
        }
        return found->second.front();
    }

    // 追加一项：不替换该 mime 的已有条目（对位 append）。
    void append(const QString &mimeType, const IDataTransferItem &value)
    {
        const auto found = m_entries.find(mimeType);
        if (found != m_entries.end())
        {
            found->second.push_back(value);
        }
        else
        {
            m_entries[toKey(mimeType)] = std::vector<IDataTransferItem>{value};
        }
    }

    // 替换该 mime 的全部条目（对位 replace）。
    void replace(const QString &mimeType, const IDataTransferItem &value)
    {
        m_entries[toKey(mimeType)] = std::vector<IDataTransferItem>{value};
    }

    // 移除该 mime 的全部条目（对位 delete；C++ 关键字故编成 remove）。
    void remove(const QString &mimeType) { m_entries.erase(toKey(mimeType)); }

private:
    QString toKey(const QString &mimeType) const { return mimeType.toLower(); }

    std::map<QString, std::vector<IDataTransferItem>> m_entries;
};

// 对位 dataTransfer.ts:187 UriList。
struct UriList
{
    static QString create(const std::vector<QVariant> &entries)
    {
        std::vector<QString> strings;
        strings.reserve(entries.size());
        for (const QVariant &entry : entries)
        {
            if (entry.canConvert<URI>())
            {
                strings.push_back(entry.value<URI>().toString());
            }
            else
            {
                strings.push_back(entry.toString());
            }
        }
        const std::vector<QString> unique = foundation::distinct(strings);
        QStringList list;
        for (const QString &value : unique)
        {
            list.append(value);
        }
        return list.join(QStringLiteral("\r\n"));
    }

    static std::vector<QString> split(const QString &str)
    {
        std::vector<QString> result;
        for (const QString &part : str.split(QStringLiteral("\r\n")))
        {
            result.push_back(part);
        }
        return result;
    }

    static std::vector<QString> parse(const QString &str)
    {
        std::vector<QString> result;
        for (const QString &value : split(str))
        {
            if (!value.startsWith(QLatin1Char('#')))
            {
                result.push_back(value);
            }
        }
        return result;
    }
};

} // namespace nextpilot::plotscope::base
