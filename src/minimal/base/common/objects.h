#pragma once

// 对位 VSCode `src/vs/base/common/objects.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `mixin`（objects.ts:93-118）
//   - `equals`（objects.ts:120-172）
//   - `safeStringify`（:178-200）、`stableStringify`（:202-256）、`_stableStringify`（:215-244）
//   - `distinct`（:258-284）、`getCaseInsensitive`（:286-290）、`filter`（:292-300）、
//     `mapValues`（:302-312）
//   - `cloneAndChange` / `_cloneAndChange`（:60-90）：`changer` 的「返回 undefined 表示不改」用
//     `std::optional<QJsonValue>` 承载（空 optional 即不改）。
//
// 未承载（如实标注，不立空壳）：
//   - `deepClone`（objects.ts:9-23）：C++ 值类型赋值即深拷贝，无对应运行期行为可写。
//   - `deepFreeze`（:25-49）：C++ 用 `const` 表达只读，无运行期冻结动作。
//   - `_cloneAndChange` 的 `seen` 递归检测（:82-84）：`QJsonValue` 是值类型、构不出环，
//     该分支在承载形态下不可达，故不设 `seen` 参数。
//
// 语言承载差异（如实标注）：
//   - 基准入参是任意 JS 对象（`obj = { [key: string]: any }`）；C++ 无同形态动态对象，
//     收窄到 JSON 值域：对象参数用 `QJsonObject`，任意值用 `QJsonValue`。
//   - `mixin` 的「key 已存在于 destination」用 `destination.contains` 判定。
//   - `safeStringify` / `stableStringify` 的循环引用替换成 `"[Circular]"` 的分支不承载（同上，
//     `QJsonValue` 构不出环）；`stableStringify` 顶层 `undefined` 用 `QJsonValue::Undefined`
//     承载，返回字符串 `"undefined"`，与基准一致。
//   - 标量的 JSON 文本由 `QJsonArray{value}` 包一层再剥去首尾方括号得到，与 `JSON.stringify`
//     对标量的输出（含字符串引号与转义）一致。

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

namespace nextpilot::plotscope::base {

/**
 * Copies all properties of source into destination. The optional parameter "overwrite" allows to control
 * if existing properties on the destination should be overwritten or not. Defaults to true (overwrite).
 */
inline QJsonObject mixin(QJsonObject destination, const QJsonObject &source, bool overwrite = true)
{
    for (auto it = source.constBegin(); it != source.constEnd(); ++it)
    {
        const QString &key = it.key();
        if (destination.contains(key))
        {
            if (overwrite)
            {
                const QJsonValue destinationValue = destination.value(key);
                if (destinationValue.isObject() && it.value().isObject())
                {
                    destination.insert(key, mixin(destinationValue.toObject(), it.value().toObject(), overwrite));
                }
                else
                {
                    destination.insert(key, it.value());
                }
            }
        }
        else
        {
            destination.insert(key, it.value());
        }
    }
    return destination;
}

// objects.ts:120 `export function equals(one: any, other: any): boolean`
inline bool equals(const QJsonValue &one, const QJsonValue &other)
{
    if (one == other)
    {
        return true;
    }
    if (one.isUndefined() || one.isNull() || other.isUndefined() || other.isNull())
    {
        return false;
    }
    if (one.type() != other.type())
    {
        return false;
    }
    if (!one.isObject() && !one.isArray())
    {
        return false;
    }
    if (one.isArray() != other.isArray())
    {
        return false;
    }

    if (one.isArray())
    {
        const QJsonArray arrayOne = one.toArray();
        const QJsonArray arrayOther = other.toArray();
        if (arrayOne.size() != arrayOther.size())
        {
            return false;
        }
        for (int i = 0; i < arrayOne.size(); ++i)
        {
            if (!equals(arrayOne.at(i), arrayOther.at(i)))
            {
                return false;
            }
        }
        return true;
    }

    const QJsonObject objectOne = one.toObject();
    const QJsonObject objectOther = other.toObject();

    QStringList oneKeys = objectOne.keys();
    oneKeys.sort();
    QStringList otherKeys = objectOther.keys();
    otherKeys.sort();

    if (oneKeys != otherKeys)
    {
        return false;
    }
    for (const QString &key : oneKeys)
    {
        if (!equals(objectOne.value(key), objectOther.value(key)))
        {
            return false;
        }
    }
    return true;
}

/**
 * Calls `JSON.Stringify` with a replacer to break apart any circular references.
 */
inline QString safeStringify(const QJsonValue &obj)
{
    if (obj.isObject())
    {
        return QString::fromUtf8(QJsonDocument(obj.toObject()).toJson(QJsonDocument::Compact));
    }
    if (obj.isArray())
    {
        return QString::fromUtf8(QJsonDocument(obj.toArray()).toJson(QJsonDocument::Compact));
    }
    const QString wrapped = QString::fromUtf8(QJsonDocument(QJsonArray{obj}).toJson(QJsonDocument::Compact));
    return wrapped.mid(1, wrapped.size() - 2);
}

// objects.ts:215 `function _stableStringify(value, seen): string`
inline QString _stableStringify(const QJsonValue &value)
{
    if (!value.isObject() && !value.isArray())
    {
        return safeStringify(value);
    }

    if (value.isArray())
    {
        QStringList parts;
        for (const QJsonValue &item : value.toArray())
        {
            parts.append(_stableStringify(item));
        }
        return QStringLiteral("[") + parts.join(QStringLiteral(",")) + QStringLiteral("]");
    }

    const QJsonObject object = value.toObject();
    QStringList keys = object.keys();
    keys.sort();

    QStringList parts;
    for (const QString &key : keys)
    {
        parts.append(safeStringify(QJsonValue(key)) + QStringLiteral(":") + _stableStringify(object.value(key)));
    }
    return QStringLiteral("{") + parts.join(QStringLiteral(",")) + QStringLiteral("}");
}

/**
 * Like `JSON.stringify`, but with deterministic ordering of object keys so that
 * structurally equal inputs always produce the same string.
 */
inline QString stableStringify(const QJsonValue &value)
{
    if (value.isUndefined())
    {
        return QStringLiteral("undefined");
    }
    return _stableStringify(value);
}

/**
 * Returns an object that has keys for each value that is different in the base object.
 */
inline QJsonObject distinct(const QJsonObject &base, const QJsonObject &target)
{
    QJsonObject result;

    for (auto it = target.constBegin(); it != target.constEnd(); ++it)
    {
        if (!equals(base.value(it.key()), it.value()))
        {
            result.insert(it.key(), it.value());
        }
    }

    return result;
}

// objects.ts:286 `export function getCaseInsensitive(target: obj, key: string): unknown`
inline QJsonValue getCaseInsensitive(const QJsonObject &target, const QString &key)
{
    const QString lowercaseKey = key.toLower();
    for (auto it = target.constBegin(); it != target.constEnd(); ++it)
    {
        if (it.key().toLower() == lowercaseKey)
        {
            return it.value();
        }
    }
    return target.value(key);
}

// objects.ts:292 `export function filter(obj: obj, predicate: (key: string, value: any) => boolean): obj`
inline QJsonObject filter(const QJsonObject &obj,
                          const std::function<bool(const QString &, const QJsonValue &)> &predicate)
{
    QJsonObject result;
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it)
    {
        if (predicate(it.key(), it.value()))
        {
            result.insert(it.key(), it.value());
        }
    }
    return result;
}

// objects.ts:292 `export function mapValues<T, R>(obj, fn: (value, key) => R)`
inline QJsonObject mapValues(const QJsonObject &obj,
                             const std::function<QJsonValue(const QJsonValue &, const QString &)> &fn)
{
    QJsonObject result;
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it)
    {
        result.insert(it.key(), fn(it.value(), it.key()));
    }
    return result;
}

// objects.ts:64 `function _cloneAndChange(obj, changer, seen)`
inline QJsonValue _cloneAndChange(const QJsonValue &obj,
                                  const std::function<std::optional<QJsonValue>(const QJsonValue &)> &changer)
{
    if (obj.isUndefined() || obj.isNull())
    {
        return obj;
    }

    const std::optional<QJsonValue> changed = changer(obj);
    if (changed.has_value())
    {
        return *changed;
    }

    if (obj.isArray())
    {
        QJsonArray result;
        for (const QJsonValue &element : obj.toArray())
        {
            result.append(_cloneAndChange(element, changer));
        }
        return result;
    }

    if (obj.isObject())
    {
        QJsonObject result;
        const QJsonObject source = obj.toObject();
        for (auto it = source.constBegin(); it != source.constEnd(); ++it)
        {
            result.insert(it.key(), _cloneAndChange(it.value(), changer));
        }
        return result;
    }

    return obj;
}

// objects.ts:60 `export function cloneAndChange(obj, changer)`
inline QJsonValue cloneAndChange(const QJsonValue &obj,
                                 const std::function<std::optional<QJsonValue>(const QJsonValue &)> &changer)
{
    return _cloneAndChange(obj, changer);
}

} // namespace nextpilot::plotscope::base
