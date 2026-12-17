#pragma once

// 对位 VSCode `src/vs/base/common/marshalling.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`stringify`（marshalling.ts:11）、`parse`（:15）、`MarshalledObject`（:21）、
// `replacer`（:26）、`Deserialize<T>`/`Revived<T>`（:38-44）、`revive`（:46）。
//
// 承载差异（如实标注）：
//   - 基准 `unknown`/`any` 载荷落 `QVariant`（本仓通用载荷容器，与 uriIpc.h 同一约定）：
//     对象/数组分别是 `QVariantMap`/`QVariantList`，`null` 是无效 `QVariant`。
//   - 基准 `JSON.stringify(obj, replacer)` / `JSON.parse(text)` 落 `QJsonDocument`：`fromVariant`
//     已按基准 `Date.prototype.toJSON()` 语义把 `QDateTime` 写成 ISO 字符串，故 `replacer` 只剩
//     RegExp 分支，且该分支在 C++ 侧无触发点（正则不进 QVariant，见下条）。
//   - 基准 `value instanceof RegExp` 落 `QRegularExpression`，它不是 QVariant 的内置类型，
//     故正则在载荷里只有 `{$mid: Regexp, source, flags}` 标记 map 这一种形态（与 uriIpc.h
//     已登记的 URI 标记 map 约定同构）。
//   - 基准 `$mid` 字段名在 C++ 不能作标识符：`MarshalledObject` 的字段落成 `mid`。
//   - 基准 `T extends UriComponents ? URI : ...` 的类型级映射（mapped/conditional type）在 C++ 无
//     对应机制，故 `Deserialize<T>` / `Revived<T>` 不承载（如实缺失，非退化实现）。
//   - `depth > 200` 的递归保护按基准原值搬运。

#include "base/common/buffer.h"
#include "base/common/marshallingIds.h"
#include "base/common/uri.h"

#include <QByteArray>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

namespace nextpilot::plotscope::foundation {

// marshalling.ts:21 `export interface MarshalledObject { $mid: MarshalledId }`
struct MarshalledObject
{
    base::MarshalledId mid; // 基准字段名 `$mid`（`$` 不能作 C++ 标识符）
};

// marshalling.ts:26 `function replacer(key: string, value: any): any`
// 基准把 `RegExp` 改写成 `{$mid: Regexp, source, flags}`；本仓正则本就是该标记 map 形态，
// 故与基准 replacer 对本仓可见值等价（原样返回）。
inline QVariant replacer(const QString &key, const QVariant &value)
{
    Q_UNUSED(key)
    return value;
}

// marshalling.ts:11 `export function stringify(obj: unknown): string`
inline QString stringify(const QVariant &obj)
{
    // 基准 `JSON.stringify(obj, replacer)`（无缩进参数 → 紧凑输出）。
    const QVariant replaced = replacer(QString(), obj);
    const QJsonDocument document = QJsonDocument::fromVariant(replaced);
    return QString::fromUtf8(document.toJson(QJsonDocument::Compact));
}

// marshalling.ts:47 `export function revive<T = any>(obj: any, depth = 0): Revived<T>`
inline QVariant revive(const QVariant &obj, int depth = 0)
{
    // 基准 `if (!obj || depth > 200) return obj;`（`!obj` 覆盖 null/undefined/0/''，本仓以
    // 无效 QVariant 对位 null/undefined，其余零值不属 object 分支，后续判定自然跳过）。
    if (!obj.isValid() || depth > 200)
    {
        return obj;
    }

    // 基准 `typeof obj === 'object'`
    if (obj.typeId() == QMetaType::QVariantMap)
    {
        QVariantMap map = obj.toMap();

        // 基准 `switch ((<MarshalledObject>obj).$mid)`
        const QVariant mid = map.value(QStringLiteral("$mid"));
        if (mid.isValid())
        {
            switch (static_cast<base::MarshalledId>(mid.toInt()))
            {
                case base::MarshalledId::Uri:
                    // 基准 `URI.revive(obj)`：本仓 URI 不进 QVariant，以 `$mid` 标记 map 承载
                    // （uriIpc.h 已登记的同一约定），故原样保留标记 map。
                    return map;
                case base::MarshalledId::Regexp:
                    // 基准 `new RegExp(obj.source, obj.flags)`：正则在本仓载荷里只有标记 map 形态。
                    return map;
                case base::MarshalledId::Date:
                    // 基准 `new Date(obj.source)`：source 为毫秒时间戳。
                    return QDateTime::fromMSecsSinceEpoch(map.value(QStringLiteral("source")).toLongLong());
                default: break;
            }
        }

        // 基准 `if (obj instanceof VSBuffer || obj instanceof Uint8Array) return obj;`
        if (obj.typeId() == QMetaType::QByteArray)
        {
            return obj;
        }

        // 基准 `for (const key in obj) { if (hasOwnProperty.call(obj, key)) obj[key] = revive(obj[key], depth + 1); }`
        for (auto it = map.begin(); it != map.end(); ++it)
        {
            it.value() = revive(it.value(), depth + 1);
        }
        return map;
    }

    if (obj.typeId() == QMetaType::QVariantList)
    {
        // 基准 `for (let i = 0; i < obj.length; ++i) obj[i] = revive(obj[i], depth + 1);`
        QVariantList list = obj.toList();
        for (QVariant &item : list)
        {
            item = revive(item, depth + 1);
        }
        return list;
    }

    // 基准 `if (obj instanceof VSBuffer || obj instanceof Uint8Array) return obj;`
    if (obj.typeId() == QMetaType::QByteArray)
    {
        return obj;
    }

    return obj;
}

// marshalling.ts:15 `export function parse(text: string): any`
inline QVariant parse(const QString &text)
{
    // 基准 `let data = JSON.parse(text); data = revive(data); return data;`
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
    const QVariant data =
        document.isArray() ? QVariant(document.array().toVariantList()) : QVariant(document.object().toVariantMap());
    return revive(data);
}

} // namespace nextpilot::plotscope::foundation
