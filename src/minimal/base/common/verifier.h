#pragma once

// 对位 VSCode `src/vs/base/common/verifier.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `IVerifier`（verifier.ts:6）、`Verifier`（:10）、`BooleanVerifier`（:26）、
// `NumberVerifier`（:32）、`SetVerifier`（:38）、`EnumVerifier`（:44）、`ObjectVerifier`（:56）、
// `verifyObject`（:73）。
//
// 语言映射：
//   - 基准 `verify(value: unknown): T` 的 `unknown` 一律用 `QVariant` 承载；类型判定就近用
//     `QVariant` 的类型查询（`BooleanVerifier`/`NumberVerifier` 用 `typeId`，`SetVerifier` 用
//     `QMetaType::fromType<QSet<T>>()`，`EnumVerifier` 用允许值表包含判定）。
//   - `isObject`（types.ts）尚未承载，`ObjectVerifier::isType` 用 `value.metaType()` 与
//     `QMetaType::fromType<QVariantMap>()` 比较承载同一判定。
//   - `ObjectVerifier` 的映射类型 `{ [K in keyof T]: IVerifier<T[K]> }` 是逐字段异构的，C++ 无
//     mapped type；此处用 `std::map<QString, std::function<QVariant(const QVariant &)>>` 承载，
//     每个键存一个已绑定的逐字段校验闭包，`verifyObject` 的遍历顺序与基准 `for (const key in ...)`
//     一致（按映射键序）。
//   - `Object.create(null)` 的结果对象用 `QVariantMap` 承载。

#include <QMetaType>
#include <QSet>
#include <QString>
#include <QVariant>
#include <QVariantMap>

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::base {

template <typename T> struct IVerifier
{
    virtual ~IVerifier() = default;
    virtual T verify(const QVariant &value) = 0;
};

template <typename T> class Verifier : public IVerifier<T>
{
protected:
    const T defaultValue;

    virtual bool isType(const QVariant &value) = 0;

public:
    explicit Verifier(T defaultValue) : defaultValue(std::move(defaultValue)) {}

    T verify(const QVariant &value) override
    {
        if (!this->isType(value))
        {
            return this->defaultValue;
        }

        return value.value<T>();
    }
};

class BooleanVerifier final : public Verifier<bool>
{
protected:
    bool isType(const QVariant &value) override { return value.typeId() == QMetaType::Bool; }

public:
    using Verifier<bool>::Verifier;
};

class NumberVerifier final : public Verifier<double>
{
protected:
    bool isType(const QVariant &value) override
    {
        // 基准 `typeof value === 'number'`：整型与浮点统一落成 number。
        const int id = value.typeId();
        return id == QMetaType::Double || id == QMetaType::Float || id == QMetaType::Int || id == QMetaType::UInt ||
               id == QMetaType::LongLong || id == QMetaType::ULongLong;
    }

public:
    using Verifier<double>::Verifier;
};

template <typename T> class SetVerifier final : public Verifier<QSet<T>>
{
protected:
    bool isType(const QVariant &value) override { return value.metaType() == QMetaType::fromType<QSet<T>>(); }

public:
    using Verifier<QSet<T>>::Verifier;
};

template <typename T> class EnumVerifier final : public Verifier<T>
{
private:
    const std::vector<T> allowedValues;

public:
    EnumVerifier(T defaultValue, std::vector<T> allowedValues)
        : Verifier<T>(std::move(defaultValue)), allowedValues(std::move(allowedValues))
    {
    }

protected:
    bool isType(const QVariant &value) override
    {
        if (!value.canConvert<T>())
        {
            return false;
        }
        const T candidate = value.value<T>();
        for (const T &allowed : allowedValues)
        {
            if (allowed == candidate)
            {
                return true;
            }
        }
        return false;
    }
};

template <typename T>
QVariantMap verifyObject(const std::map<QString, std::function<QVariant(const QVariant &)>> &verifiers,
                         const QVariantMap &value);

template <typename T> class ObjectVerifier : public Verifier<T>
{
private:
    const std::map<QString, std::function<QVariant(const QVariant &)>> verifier;

public:
    ObjectVerifier(T defaultValue, std::map<QString, std::function<QVariant(const QVariant &)>> verifier)
        : Verifier<T>(std::move(defaultValue)), verifier(std::move(verifier))
    {
    }

    T verify(const QVariant &value) override
    {
        if (!this->isType(value))
        {
            return this->defaultValue;
        }
        const QVariantMap verified = verifyObject<T>(this->verifier, value.toMap());
        return QVariant(verified).value<T>();
    }

protected:
    bool isType(const QVariant &value) override { return value.metaType() == QMetaType::fromType<QVariantMap>(); }
};

template <typename T>
QVariantMap verifyObject(const std::map<QString, std::function<QVariant(const QVariant &)>> &verifiers,
                         const QVariantMap &value)
{
    QVariantMap result;

    for (const auto &entry : verifiers)
    {
        result.insert(entry.first, entry.second(value.value(entry.first)));
    }

    return result;
}

} // namespace nextpilot::plotscope::base
