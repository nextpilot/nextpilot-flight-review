#pragma once

// 对位 VSCode `src/vs/base/common/uriIpc.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IURITransformer`（uriIpc.ts:11）、`UriParts`（:18）、`IRawURITransformer`（:26）、
// `URITransformer`（:36）、`_transformOutgoingURIs`（:82）、`transformOutgoingURIs`（:107）、
// `_transformIncomingURIs`（:117）、`transformIncomingURIs`（:147）、`transformAndReviveIncomingURIs`（:156）。
//
// 语言映射：
//   - 基准的 `any` 载荷在本仓落成 `QVariant`（宿主唯一的通用载荷容器），对象/数组分别走
//     `QVariantMap` / `QVariantList` 分支；`null`（“无变化”哨兵）落成无效 `QVariant`。
//   - URI 在 QVariant 载荷里的形态沿用基准 marshalling 的 `$mid: MarshalledId.Uri` 标记 map；
//     基准 `URI.revive` 产出的 URI 对象在本仓同样以该 map 形态承载（URI 值不直接进 QVariant）。
//   - 基准 `instanceof VSBuffer` 的“字节缓冲区不遍历”分支落成 `QByteArray` 类型判定。
//   - `URITransformer` 持有 raw 变换器：基准靠 JS GC 保证存活，C++ 用 `std::shared_ptr` 承载所有权。
//   - 基准 `DefaultURITransformer` 是匿名类的单例常量；C++ 无匿名类实例形态，identity 变换器
//     由使用方按 `IURITransformer` 自行实现，故不承载。

#include "base/common/marshallingIds.h"
#include "base/common/uri.h"
#include "base/common/buffer.h"

#include <QByteArray>
#include <QMetaType>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <memory>
#include <optional>

namespace nextpilot::plotscope::foundation {

// 对位 uriIpc.ts:11 IURITransformer。
struct IURITransformer
{
    virtual ~IURITransformer() = default;
    virtual UriComponents transformIncoming(const UriComponents &uri) const = 0;
    virtual UriComponents transformOutgoing(const UriComponents &uri) const = 0;
    virtual URI transformOutgoingURI(const URI &uri) const = 0;
    virtual QString transformOutgoingScheme(const QString &scheme) const = 0;
};

// 对位 uriIpc.ts:18 UriParts。
struct UriParts
{
    QString scheme;
    std::optional<QString> authority;
    std::optional<QString> path;
    std::optional<QString> query;
    std::optional<QString> fragment;

    // 逐字段等值：承载基准 `result === uri` 的“未变换”判定。
    bool operator==(const UriParts &other) const
    {
        return scheme == other.scheme && authority == other.authority && path == other.path && query == other.query &&
               fragment == other.fragment;
    }
    bool operator!=(const UriParts &other) const { return !(*this == other); }
};

// 对位 uriIpc.ts:26 IRawURITransformer：三个成员都是函数值，按 TS 的 interface 字面量语义
// 落成函数成员聚合（对象字面量 → 聚合初始化，无需具名实现类）。
struct IRawURITransformer
{
    std::function<UriParts(const UriParts &uri)> transformIncoming;
    std::function<UriParts(const UriParts &uri)> transformOutgoing;
    std::function<QString(const QString &scheme)> transformOutgoingScheme;
};

// 对位 uriIpc.ts:36 URITransformer：把 raw（UriParts 级）变换器包装成 UriComponents/URI 级。
class URITransformer : public IURITransformer
{
public:
    explicit URITransformer(IRawURITransformer uriTransformer) : _uriTransformer(std::move(uriTransformer)) {}

    UriComponents transformIncoming(const UriComponents &uri) const override;
    UriComponents transformOutgoing(const UriComponents &uri) const override;
    URI transformOutgoingURI(const URI &uri) const override;
    QString transformOutgoingScheme(const QString &scheme) const override;

private:
    IRawURITransformer _uriTransformer;
};

namespace {

} // namespace

// 对位 uriIpc.ts:44 transformIncoming(uri)。
inline UriComponents URITransformer::transformIncoming(const UriComponents &uri) const
{
    const UriParts parts{uri.scheme, uri.authority, uri.path, uri.query, uri.fragment};
    const UriParts result = this->_uriTransformer.transformIncoming(parts);
    // 基准 `result === uri ? uri : toJSON(URI.from(result))`：C++ 值语义按逐段等值判定。
    return result == parts
               ? uri
               : URI::from(UriComponents{result.scheme, result.authority, result.path, result.query, result.fragment})
                     .toJSON();
}

// 对位 uriIpc.ts:49 transformOutgoing(uri)。
inline UriComponents URITransformer::transformOutgoing(const UriComponents &uri) const
{
    const UriParts parts{uri.scheme, uri.authority, uri.path, uri.query, uri.fragment};
    const UriParts result = this->_uriTransformer.transformOutgoing(parts);
    return result == parts
               ? uri
               : URI::from(UriComponents{result.scheme, result.authority, result.path, result.query, result.fragment})
                     .toJSON();
}

// 对位 uriIpc.ts:54 transformOutgoingURI(uri)。
inline URI URITransformer::transformOutgoingURI(const URI &uri) const
{
    const UriParts parts{uri.scheme(), uri.authority(), uri.path(), uri.query(), uri.fragment()};
    const UriParts result = this->_uriTransformer.transformOutgoing(parts);
    return result == parts
               ? uri
               : URI::from(UriComponents{result.scheme, result.authority, result.path, result.query, result.fragment});
}

// 对位 uriIpc.ts:59 transformOutgoingScheme(scheme)。
inline QString URITransformer::transformOutgoingScheme(const QString &scheme) const
{
    return this->_uriTransformer.transformOutgoingScheme(scheme);
}

// 对位 uriIpc.ts:82 _transformOutgoingURIs(obj, transformer, depth)：深度遍历载荷替换 URI。
inline QVariant _transformOutgoingURIs(const QVariant &obj, const IURITransformer &transformer, int depth)
{
    if (!obj.isValid() || depth > 200)
    {
        return QVariant();
    }

    const int typeId = obj.metaType().id();
    if (typeId == QMetaType::QVariantMap)
    {
        QVariantMap map = obj.toMap();
        if (map.value(QStringLiteral("$mid")).toInt() == static_cast<int>(base::MarshalledId::Uri))
        {
            const UriComponents components{
                map.value(QStringLiteral("scheme")).toString(),
                map.contains(QStringLiteral("authority"))
                    ? std::optional<QString>(map.value(QStringLiteral("authority")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("path"))
                    ? std::optional<QString>(map.value(QStringLiteral("path")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("query"))
                    ? std::optional<QString>(map.value(QStringLiteral("query")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("fragment"))
                    ? std::optional<QString>(map.value(QStringLiteral("fragment")).toString())
                    : std::nullopt};
            const UriComponents transformed = transformer.transformOutgoing(components);

            QVariantMap result;
            result.insert(QStringLiteral("$mid"), static_cast<int>(base::MarshalledId::Uri));
            result.insert(QStringLiteral("scheme"), transformed.scheme);
            if (transformed.authority)
            {
                result.insert(QStringLiteral("authority"), *transformed.authority);
            }
            if (transformed.path)
            {
                result.insert(QStringLiteral("path"), *transformed.path);
            }
            if (transformed.query)
            {
                result.insert(QStringLiteral("query"), *transformed.query);
            }
            if (transformed.fragment)
            {
                result.insert(QStringLiteral("fragment"), *transformed.fragment);
            }
            return result;
        }

        // walk object
        bool changed = false;
        for (auto it = map.begin(); it != map.end(); ++it)
        {
            const QVariant replacement = _transformOutgoingURIs(*it, transformer, depth + 1);
            if (replacement.isValid())
            {
                *it = replacement;
                changed = true;
            }
        }
        return changed ? QVariant::fromValue(map) : QVariant();
    }

    if (typeId == QMetaType::QVariantList)
    {
        QVariantList list = obj.toList();
        bool changed = false;
        for (int i = 0; i < list.size(); i++)
        {
            const QVariant replacement = _transformOutgoingURIs(list.at(i), transformer, depth + 1);
            if (replacement.isValid())
            {
                list[i] = replacement;
                changed = true;
            }
        }
        return changed ? QVariant::fromValue(list) : QVariant();
    }

    return QVariant();
}

// 对位 uriIpc.ts:107 transformOutgoingURIs(obj, transformer)。
inline QVariant transformOutgoingURIs(const QVariant &obj, const IURITransformer &transformer)
{
    const QVariant result = _transformOutgoingURIs(obj, transformer, 0);
    return result.isValid() ? result : obj;
}

// 对位 uriIpc.ts:117 _transformIncomingURIs(obj, transformer, revive, depth)。
inline QVariant _transformIncomingURIs(const QVariant &obj, const IURITransformer &transformer, bool revive, int depth)
{
    if (!obj.isValid() || depth > 200)
    {
        return QVariant();
    }

    const int typeId = obj.metaType().id();

    // 字节缓冲区不是 URI 载体，不深入（基准 `obj instanceof VSBuffer → null`）。
    if (typeId == QMetaType::QByteArray)
    {
        return QVariant();
    }

    if (typeId == QMetaType::QVariantMap)
    {
        QVariantMap map = obj.toMap();
        if (map.value(QStringLiteral("$mid")).toInt() == static_cast<int>(base::MarshalledId::Uri))
        {
            const UriComponents components{
                map.value(QStringLiteral("scheme")).toString(),
                map.contains(QStringLiteral("authority"))
                    ? std::optional<QString>(map.value(QStringLiteral("authority")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("path"))
                    ? std::optional<QString>(map.value(QStringLiteral("path")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("query"))
                    ? std::optional<QString>(map.value(QStringLiteral("query")).toString())
                    : std::nullopt,
                map.contains(QStringLiteral("fragment"))
                    ? std::optional<QString>(map.value(QStringLiteral("fragment")).toString())
                    : std::nullopt};
            const UriComponents transformed = transformer.transformIncoming(components);

            // 非 revive 时基准返回纯 UriComponents；revive 时返回 URI 对象，
            // 本仓以 `$mid` 标记 map 承载 URI（URI.revive 的形态）。
            QVariantMap result;
            if (revive)
            {
                result.insert(QStringLiteral("$mid"), static_cast<int>(base::MarshalledId::Uri));
            }
            result.insert(QStringLiteral("scheme"), transformed.scheme);
            if (transformed.authority)
            {
                result.insert(QStringLiteral("authority"), *transformed.authority);
            }
            if (transformed.path)
            {
                result.insert(QStringLiteral("path"), *transformed.path);
            }
            if (transformed.query)
            {
                result.insert(QStringLiteral("query"), *transformed.query);
            }
            if (transformed.fragment)
            {
                result.insert(QStringLiteral("fragment"), *transformed.fragment);
            }
            return result;
        }

        // walk object
        bool changed = false;
        for (auto it = map.begin(); it != map.end(); ++it)
        {
            const QVariant replacement = _transformIncomingURIs(*it, transformer, revive, depth + 1);
            if (replacement.isValid())
            {
                *it = replacement;
                changed = true;
            }
        }
        return changed ? QVariant::fromValue(map) : QVariant();
    }

    if (typeId == QMetaType::QVariantList)
    {
        QVariantList list = obj.toList();
        bool changed = false;
        for (int i = 0; i < list.size(); i++)
        {
            const QVariant replacement = _transformIncomingURIs(list.at(i), transformer, revive, depth + 1);
            if (replacement.isValid())
            {
                list[i] = replacement;
                changed = true;
            }
        }
        return changed ? QVariant::fromValue(list) : QVariant();
    }

    return QVariant();
}

// 对位 uriIpc.ts:147 transformIncomingURIs(obj, transformer)。
inline QVariant transformIncomingURIs(const QVariant &obj, const IURITransformer &transformer)
{
    const QVariant result = _transformIncomingURIs(obj, transformer, false, 0);
    return result.isValid() ? result : obj;
}

// 对位 uriIpc.ts:156 transformAndReviveIncomingURIs(obj, transformer)。
inline QVariant transformAndReviveIncomingURIs(const QVariant &obj, const IURITransformer &transformer)
{
    const QVariant result = _transformIncomingURIs(obj, transformer, true, 0);
    return result.isValid() ? result : obj;
}

} // namespace nextpilot::plotscope::foundation
