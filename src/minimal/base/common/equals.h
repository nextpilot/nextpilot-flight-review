#pragma once

// 对位 VSCode `src/vs/base/common/equals.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `EqualityComparer<T>`（equals.ts:17）、`IEquatable<T>`（equals.ts:19-21）。
//   - `strictEquals`（:26）、`strictEqualsC`（:30）。
//   - `arrayEquals`（:38）、`arrayEqualsC`（:46）。
//   - `structuralEquals`（:53）、`structuralEqualsC`（:98）。
//   - `getStructuralKey`（:106）。
//   - `jsonStringifyEquals`（:143）、`jsonStringifyEqualsC`（:150）。
//   - `thisEqualsC`（:157）、`equalsIfDefined`（:164）、`equalsIfDefinedC`（:174）。
//
// 未承载（如实标注，不立空壳）：
//   - `export namespace equals`（equals.ts:189-206）：它把上面各函数收成命名空间成员别名。
//     C++ 里命名空间名与函数名在同一作用域不能共存，而 `foundation::equals` 已是
//     `arrays.ts` 的数组比较函数（见 `arrays.h`），故不承载该命名空间，成员保持顶层原名。
//
// 语言承载差异（如实标注）：
//   - `EqualityComparer<T>` 用 `std::function<bool(const T&, const T&)>` 承载。
//   - 可选比较器（基准 `itemEquals?: EqualityComparer<T>`，缺省回落 `strictEquals`）用
//     「默认实参 + 空 function 判定」承载，语义同基准的 `itemEquals ?? strictEquals`。
//   - `T | undefined | null` 用 `std::optional<T>` 承载：空 optional 即基准的 undefined/null。
//   - `structuralEquals` / `getStructuralKey` / `jsonStringifyEquals` 的入参在基准是任意 JS 值
//     （靠 `Object.getPrototypeOf` 判定普通对象）；C++ 无同形态动态对象，收窄到 JSON 值域
//     `QJsonValue`，对数组按序、对象按键无序递归，标量按严格相等——与基准在 JSON 数据上同义。
//   - `getStructuralKey` 里「非普通对象用 WeakMap 分配 id」的分支未承载：`QJsonValue` 值域内
//     不存在带原型链的对象，该分支在承载形态下不可达。

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// equals.ts:17 `export type EqualityComparer<T> = (a: T, b: T) => boolean`
template <typename T> using EqualityComparer = std::function<bool(const T &, const T &)>;

// equals.ts:19 `export interface IEquatable<T>`
template <typename T> class IEquatable
{
public:
    virtual ~IEquatable() = default;

    virtual bool equals(const T &other) const = 0;
};

// equals.ts:26 `export function strictEquals<T>(a: T, b: T): boolean`
template <typename T> inline bool strictEquals(const T &a, const T &b) { return a == b; }

// equals.ts:30 `export function strictEqualsC<T>(): EqualityComparer<T>`
template <typename T> inline EqualityComparer<T> strictEqualsC()
{
    return [](const T &a, const T &b) { return a == b; };
}

// equals.ts:38 `export function arrayEquals<T>(a, b, itemEquals?): boolean`
// 缺省比较器回落 `strictEquals`（基准 `itemEquals ?? strictEquals`）用重载承载。
template <typename T, typename F>
inline bool arrayEquals(const std::vector<T> &a, const std::vector<T> &b, F itemEquals)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (!itemEquals(a[i], b[i]))
        {
            return false;
        }
    }
    return true;
}

template <typename T> inline bool arrayEquals(const std::vector<T> &a, const std::vector<T> &b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (!strictEquals(a[i], b[i]))
        {
            return false;
        }
    }
    return true;
}

// equals.ts:46 `export function arrayEqualsC<T>(itemEquals?): EqualityComparer<readonly T[]>`
template <typename T, typename F> inline EqualityComparer<std::vector<T>> arrayEqualsC(F itemEquals)
{
    return [itemEquals](const std::vector<T> &a, const std::vector<T> &b) { return arrayEquals(a, b, itemEquals); };
}

template <typename T> inline EqualityComparer<std::vector<T>> arrayEqualsC()
{
    return [](const std::vector<T> &a, const std::vector<T> &b) { return arrayEquals(a, b); };
}

// equals.ts:53 `export function structuralEquals<T>(a, b): boolean`
// Drills into arrays (items ordered) and objects (keys unordered) and uses strict equality on everything else.
inline bool structuralEquals(const QJsonValue &a, const QJsonValue &b)
{
    if (a == b)
    {
        return true;
    }

    if (a.isArray() && b.isArray())
    {
        const QJsonArray arrayA = a.toArray();
        const QJsonArray arrayB = b.toArray();
        if (arrayA.size() != arrayB.size())
        {
            return false;
        }
        for (int i = 0; i < arrayA.size(); ++i)
        {
            if (!structuralEquals(arrayA.at(i), arrayB.at(i)))
            {
                return false;
            }
        }
        return true;
    }

    if (a.isObject() && b.isObject())
    {
        const QJsonObject objectA = a.toObject();
        const QJsonObject objectB = b.toObject();
        if (objectA.size() != objectB.size())
        {
            return false;
        }
        for (auto it = objectA.constBegin(); it != objectA.constEnd(); ++it)
        {
            const auto other = objectB.constFind(it.key());
            if (other == objectB.constEnd())
            {
                return false;
            }
            if (!structuralEquals(it.value(), other.value()))
            {
                return false;
            }
        }
        return true;
    }

    return false;
}

// equals.ts:98 `export function structuralEqualsC<T>(): EqualityComparer<T>`
inline EqualityComparer<QJsonValue> structuralEqualsC()
{
    return [](const QJsonValue &a, const QJsonValue &b) { return structuralEquals(a, b); };
}

namespace equalsDetail {

// equals.ts:113 `function toNormalizedJsonStructure(t)`——数组按序、对象键按字典序归一。
inline QJsonValue toNormalizedJsonStructure(const QJsonValue &value)
{
    if (value.isArray())
    {
        QJsonArray normalized;
        for (const QJsonValue &item : value.toArray())
        {
            normalized.append(toNormalizedJsonStructure(item));
        }
        return normalized;
    }

    if (value.isObject())
    {
        const QJsonObject source = value.toObject();
        QStringList keys = source.keys();
        keys.sort();

        QJsonObject normalized;
        for (const QString &key : keys)
        {
            normalized.insert(key, toNormalizedJsonStructure(source.value(key)));
        }
        return normalized;
    }

    return value;
}

} // namespace equalsDetail

// equals.ts:106 `export function getStructuralKey(t: unknown): string`
// `getStructuralKey(a) === getStructuralKey(b) <=> structuralEquals(a, b)`
inline QString getStructuralKey(const QJsonValue &t)
{
    const QJsonDocument document(QJsonArray{equalsDetail::toNormalizedJsonStructure(t)});
    return QString::fromUtf8(document.toJson(QJsonDocument::Compact));
}

// equals.ts:143 `export function jsonStringifyEquals<T>(a, b): boolean`
// Two items are considered equal, if their stringified representations are equal.
inline bool jsonStringifyEquals(const QJsonValue &a, const QJsonValue &b)
{
    const QJsonValue normalizedA = equalsDetail::toNormalizedJsonStructure(a);
    const QJsonValue normalizedB = equalsDetail::toNormalizedJsonStructure(b);
    return QJsonDocument(QJsonArray{normalizedA}).toJson(QJsonDocument::Compact) ==
           QJsonDocument(QJsonArray{normalizedB}).toJson(QJsonDocument::Compact);
}

// equals.ts:150 `export function jsonStringifyEqualsC<T>(): EqualityComparer<T>`
inline EqualityComparer<QJsonValue> jsonStringifyEqualsC()
{
    return [](const QJsonValue &a, const QJsonValue &b) { return jsonStringifyEquals(a, b); };
}

// equals.ts:157 `export function thisEqualsC<T extends IEquatable<T>>(): EqualityComparer<T>`
template <typename T> inline EqualityComparer<T> thisEqualsC()
{
    return [](const T &a, const T &b) { return a.equals(b); };
}

// equals.ts:164 `export function equalsIfDefined<T>(v1, v2, equals): boolean`
template <typename T>
inline bool equalsIfDefined(const std::optional<T> &v1, const std::optional<T> &v2, const EqualityComparer<T> &equals)
{
    if (!v1.has_value() || !v2.has_value())
    {
        return v1.has_value() == v2.has_value();
    }
    return equals(*v1, *v2);
}

// equals.ts:174 `export function equalsIfDefinedC<T>(equals): EqualityComparer<T | undefined | null>`
template <typename T> inline EqualityComparer<std::optional<T>> equalsIfDefinedC(const EqualityComparer<T> &equals)
{
    return [equals](const std::optional<T> &v1, const std::optional<T> &v2) {
        if (!v1.has_value() || !v2.has_value())
        {
            return v1.has_value() == v2.has_value();
        }
        return equals(*v1, *v2);
    };
}

} // namespace nextpilot::plotscope::base
