#pragma once

// 对位 VSCode `src/vs/base/common/types.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载值域判定与断言工具（types.ts:11-236、:292、:349、:403）。
//
// 语言映射：
//   - 基准 `unknown` 参数在本仓落成 `const QVariant &`（宿主运行期值域只有 QVariant / QString / 容器）。
//   - 基准 `Array.isArray` 落成 `QMetaType::QVariantList`；普通对象落成 `QVariantMap`，
//     于是 `isObject` 的 “非 null / 非 array / 非 RegExp / 非 Date” 排除项由 QVariantMap 的类型判定直接覆盖。
//   - `isTypedArray`（Uint8Array 派生）落成 `QByteArray`（宿主唯一的字节数组类型）。
//   - `undefined` 落成无效 QVariant；`null` 落成 `QMetaType::Nullptr`。
//   - 基准的 TS 结构类型层（`AddFirstParameterToFunctions` / `AtLeastOne` / `OmitOptional` / `Mutable` /
//     `DeepImmutable` / `WithDefinedProps` / `DeepRequiredNonNullable` / `DeepPartial` / `PartialExcept` /
//     `KeysOfUnionType` / `FilterType` / `MakeOptionalAndTrue` / `NoInfer`）是编译期类型推导，
//     C++ 无运行期承载也无等价结构推导，故不承载。
//   - `isIterable` / `isAsyncIterable`（`Symbol.iterator` / `Symbol.asyncIterator`）在 C++ 无协议探测对象，
//     Qt 容器本身即 iterable，故不承载。
//   - 函数值反射成员（`isFunction` / `areFunctions` / `TypeConstraint` / `validateConstraint` /
//     `validateConstraints`）依赖 `typeof fn === 'function'`、`fn.length` 与 `fn.constructor`，
//     C++ 的函数值不进 QVariant，无对应运行期表示，故不承载。

#include "base/common/assert.h"

#include <QByteArray>
#include <QMetaType>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 types.ts:11 isString(str)。
inline bool isString(const QVariant &str) { return str.metaType().id() == QMetaType::QString; }

// 对位 types.ts:25 isArrayOf(value, check)：数组且每项通过类型守卫。
inline bool isArrayOf(const QVariant &value, const std::function<bool(const QVariant &)> &check)
{
    if (value.metaType().id() != QMetaType::QVariantList)
    {
        return false;
    }

    const QVariantList list = value.toList();
    for (const QVariant &item : list)
    {
        if (!check(item))
        {
            return false;
        }
    }
    return true;
}

// 对位 types.ts:18 isStringArray(value)。
// 载体差异：Qt 的 `QStringList` 已是类型化 string[]，直接成立；其余按逐项类型守卫判定。
inline bool isStringArray(const QVariant &value)
{
    if (value.metaType().id() == QMetaType::QStringList)
    {
        return true;
    }
    return isArrayOf(value, isString);
}

// 对位 types.ts:33 isObject(obj)：普通对象（QVariantMap）。
inline bool isObject(const QVariant &obj) { return obj.isValid() && obj.metaType().id() == QMetaType::QVariantMap; }

// 对位 types.ts:47 isTypedArray(obj)：字节数组（Uint8Array 派生在本仓的对应物）。
inline bool isTypedArray(const QVariant &obj) { return obj.isValid() && obj.metaType().id() == QMetaType::QByteArray; }

// 对位 types.ts:57 isNumber(obj)：数值域且非 NaN。
inline bool isNumber(const QVariant &obj)
{
    switch (obj.metaType().id())
    {
        case QMetaType::Double: return !std::isnan(obj.toDouble());
        case QMetaType::Float: return !std::isnan(static_cast<double>(obj.value<float>()));
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong: return true;
        default: return false;
    }
}

// 对位 types.ts:80 isBoolean(obj)。
inline bool isBoolean(const QVariant &obj) { return obj.isValid() && obj.metaType().id() == QMetaType::Bool; }

// 对位 types.ts:87 isUndefined(obj)：无效 QVariant。
inline bool isUndefined(const QVariant &obj) { return !obj.isValid(); }

// 对位 types.ts:101 isUndefinedOrNull(obj)。
inline bool isUndefinedOrNull(const QVariant &obj)
{
    return isUndefined(obj) || obj.metaType().id() == QMetaType::Nullptr;
}

// 对位 types.ts:94 isDefined(arg)。
inline bool isDefined(const QVariant &arg) { return !isUndefinedOrNull(arg); }

// 对位 types.ts:106 assertType(condition, type?)。
inline void assertType(bool condition, const std::optional<QString> &type = std::nullopt)
{
    if (!condition)
    {
        throw std::runtime_error(type.has_value()
                                     ? QStringLiteral("Unexpected type, expected '%1'").arg(*type).toStdString()
                                     : std::string("Unexpected type"));
    }
}

// 对位 types.ts:117 assertReturnsDefined(arg)：断言非 null/undefined 并原样返回。
inline QVariant assertReturnsDefined(const QVariant &arg)
{
    (foundation::assert)(!isUndefinedOrNull(arg), QStringLiteral("Argument is `undefined` or `null`."));
    return arg;
}

// 对位 types.ts:152 assertDefined(value, error)：null/undefined 时抛出给定消息或给定异常。
inline void assertDefined(const QVariant &value, const QString &error)
{
    if (isUndefinedOrNull(value))
    {
        throw std::runtime_error(error.toStdString());
    }
}

inline void assertDefined(const QVariant &value, const std::exception &error)
{
    if (isUndefinedOrNull(value))
    {
        throw error;
    }
}

// 对位 types.ts:163-180 assertReturnsAllDefined(...args)：逐个断言并原样返回。
// 载体差异：TS 的元组重载由 C++ 定参版本承载，入参为参数列表。
inline std::vector<QVariant> assertReturnsAllDefined(const std::vector<QVariant> &args)
{
    for (size_t i = 0; i < args.size(); i++)
    {
        if (isUndefinedOrNull(args[i]))
        {
            throw std::runtime_error(
                QStringLiteral("Assertion Failed: argument at index %1 is undefined or null").arg(i).toStdString());
        }
    }
    return args;
}

// 对位 types.ts:205 isOneOf(value, validValues)：值在给定列表内。
template <typename TType, typename TSubtype>
inline bool isOneOf(const TType &value, const std::vector<TSubtype> &validValues)
{
    return std::find(validValues.begin(), validValues.end(), value) != validValues.end();
}

// 对位 types.ts:217 typeCheck<T>(_thing)：编译期标注，运行期 no-op。
template <typename T = void> inline void typeCheck(const T &) {}

// 对位 types.ts:224 isEmptyObject(obj)：普通对象且无自有键。
inline bool isEmptyObject(const QVariant &obj) { return isObject(obj) && obj.toMap().isEmpty(); }

// 对位 types.ts:292 upcast<Base, Sub>(x)：安全的向上转型。
template <typename Base, typename Sub = Base> inline Base upcast(const Sub &x) { return x; }

// 对位 types.ts:349 SingleOrMany<T>：单个对象或其数组。
template <typename T> using SingleOrMany = std::variant<T, std::vector<T>>;

// 对位 types.ts:403 hasKey(x, key)：`key` 里列出的键必须都存在于 `x`。
inline bool hasKey(const QVariantMap &x, const QVariantMap &key)
{
    for (auto it = key.constBegin(); it != key.constEnd(); ++it)
    {
        if (!x.contains(it.key()))
        {
            return false;
        }
    }
    return true;
}

} // namespace nextpilot::plotscope::base
