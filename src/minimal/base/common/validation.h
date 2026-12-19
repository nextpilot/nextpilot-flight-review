/*---------------------------------------------------------------------------------------------
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *  Licensed under the MIT License. See License.txt in the project root for license information.
 *--------------------------------------------------------------------------------------------*/

// 对位基准 src/vs/base/common/validation.ts（VSCode 661626d0）。
//
// 承载取舍：
//  - 基准 validate 返回未命名具名联合
//    `{ content: T; error: undefined } | { content: undefined; error: ValidationError }`，
//    C++ 以 std::variant<QVariant, ValidationError> 承载同一二选一（不另造类型名）。
//  - 基准靠 TS 泛型 IValidator<T> 做静态内容类型；C++ 侧「未知值」只有一种载体，故把 T 擦除为 QVariant：
//    IValidator / ValidatorBase 不带类型参数，validate 一律收 QVariant、回 QVariant。运行期形态与基准一致
//    （对象是 QVariantMap、数组是 QVariantList、字符串是 QString、undefined 是无效 QVariant），
//    各工厂函数尾部注释保留基准的 T 语义（string / number / boolean / object / T[] / 元组 / 联合）。
//  - `Optional<T>` 在基准里只做 instanceof 标记；为保留该判定，C++ 的 Optional 同时实现 IValidator
//    并把两个方法委托给被包装 validator，ObjValidator 用 dynamic_cast 充当 instanceof。
//  - TypeOfMap / ValidatorType / vObjType / vTupleType / ExtractOptionalKeys / ExtractRequiredKeys
//    是纯编译期类型运算，无运行期承载；ObjectProperties 承载为 QVariantMap。
//  - `typeof x` 判定按 JS 语义在匿名命名空间内实现（null 归 object），与基准一致。
//  - 成员名统一加 m_ 前缀（基准无前缀），其余名字与基准一致。

#pragma once

#include "arrays.h"
#include "jsonSchema.h"

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVariant>
#include <QtCore/QVariantList>
#include <QtCore/QVariantMap>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

using foundation::mapFilter;

// 对位基准 validation.ts:31 ValidationError。
struct ValidationError
{
    QString message;
};

namespace {

// 对位基准 `typeof content`：JS 语义下 null / 数组 / 对象都归 'object'，未定义归 'undefined'。
inline QString jsTypeOf(const QVariant &content)
{
    if (!content.isValid())
    {
        return QStringLiteral("undefined");
    }
    switch (content.typeId())
    {
        case QMetaType::Bool: return QStringLiteral("boolean");
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
        case QMetaType::Double:
        case QMetaType::Float: return QStringLiteral("number");
        case QMetaType::QString: return QStringLiteral("string");
        default: return QStringLiteral("object");
    }
}

} // namespace

// 对位基准 validation.ts:7 IValidator<T>（T 擦除为 QVariant，见头注）。
class IValidator
{
public:
    virtual ~IValidator() = default;

    virtual std::variant<QVariant, ValidationError> validate(const QVariant &content) const = 0;

    virtual IJSONSchema getJSONSchema() const = 0;
};

// 对位基准 validation.ts:15 ValidatorBase<T>。
class ValidatorBase : public IValidator
{
public:
    QVariant validateOrThrow(const QVariant &content) const
    {
        const std::variant<QVariant, ValidationError> result = validate(content);
        if (std::holds_alternative<ValidationError>(result))
        {
            throw std::runtime_error(std::get<ValidationError>(result).message.toStdString());
        }
        return std::get<QVariant>(result);
    }
};

// 对位基准 validation.ts:43 TypeofValidator<TKey>（基准未导出）。
class TypeofValidator : public ValidatorBase
{
public:
    explicit TypeofValidator(const QString &type) : m_type(type) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        const QString actualType = jsTypeOf(content);
        if (actualType != m_type)
        {
            return ValidationError{QStringLiteral("Expected %1, but got %2").arg(m_type, actualType)};
        }
        return content;
    }

    IJSONSchema getJSONSchema() const override
    {
        IJSONSchema schema;
        schema.type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(m_type);
        return schema;
    }

private:
    const QString m_type;
};

// 对位基准 validation.ts:55 四个单例校验器及其工厂函数。
inline std::shared_ptr<const ValidatorBase> vString() // 基准 ValidatorBase<string>
{
    static const std::shared_ptr<const ValidatorBase> vStringValidator =
        std::make_shared<const TypeofValidator>(QStringLiteral("string"));
    return vStringValidator;
}

inline std::shared_ptr<const ValidatorBase> vNumber() // 基准 ValidatorBase<number>
{
    static const std::shared_ptr<const ValidatorBase> vNumberValidator =
        std::make_shared<const TypeofValidator>(QStringLiteral("number"));
    return vNumberValidator;
}

inline std::shared_ptr<const ValidatorBase> vBoolean() // 基准 ValidatorBase<boolean>
{
    static const std::shared_ptr<const ValidatorBase> vBooleanValidator =
        std::make_shared<const TypeofValidator>(QStringLiteral("boolean"));
    return vBooleanValidator;
}

inline std::shared_ptr<const ValidatorBase> vObjAny() // 基准 ValidatorBase<object>
{
    static const std::shared_ptr<const ValidatorBase> vObjAnyValidator =
        std::make_shared<const TypeofValidator>(QStringLiteral("object"));
    return vObjAnyValidator;
}

// 对位基准 validation.ts:73 UncheckedValidator<T>（基准未导出）。
class UncheckedValidator : public ValidatorBase
{
public:
    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override { return content; }

    IJSONSchema getJSONSchema() const override { return IJSONSchema{}; }
};

// 对位基准 validation.ts:84 vUnchecked<T>()。
inline std::shared_ptr<const ValidatorBase> vUnchecked() { return std::make_shared<const UncheckedValidator>(); }

// 对位基准 validation.ts:88 UndefinedValidator（基准未导出）。
class UndefinedValidator : public ValidatorBase
{
public:
    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        if (content.isValid())
        {
            return ValidationError{QStringLiteral("Expected undefined, but got %1").arg(jsTypeOf(content))};
        }
        return QVariant();
    }

    IJSONSchema getJSONSchema() const override { return IJSONSchema{}; }
};

// 对位基准 validation.ts:103 vUndefined()。
inline std::shared_ptr<const ValidatorBase> vUndefined() { return std::make_shared<const UndefinedValidator>(); }

// 对位基准 validation.ts:107 vUnknown()。
inline std::shared_ptr<const ValidatorBase> vUnknown() { return vUnchecked(); }

// 对位基准 validation.ts:111 ObjectProperties。
using ObjectProperties = QVariantMap;

// 对位基准 validation.ts:113 Optional<T>。
// 基准只用 instanceof 标记可缺省；C++ 额外实现 IValidator 以便与被包装者同放一个容器，
// 两个方法都按基准语义直接委托。
class Optional : public IValidator
{
public:
    explicit Optional(std::shared_ptr<const IValidator> validator) : validator(std::move(validator)) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        return validator->validate(content);
    }

    IJSONSchema getJSONSchema() const override { return validator->getJSONSchema(); }

    const std::shared_ptr<const IValidator> validator;
};

// 对位基准 validation.ts:117 vOptionalProp<T>(validator)。
inline std::shared_ptr<const IValidator> vOptionalProp(std::shared_ptr<const IValidator> validator)
{
    return std::make_shared<const Optional>(std::move(validator));
}

// 对位基准 validation.ts:135 ObjValidator<T>（基准未导出）。
class ObjValidator : public ValidatorBase
{
public:
    explicit ObjValidator(std::map<QString, std::shared_ptr<const IValidator>> properties)
        : m_properties(std::move(properties))
    {
    }

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        if (content.typeId() != QMetaType::QVariantMap)
        {
            return ValidationError{QStringLiteral("Expected object")};
        }

        const QVariantMap map = content.toMap();
        QVariantMap result;

        for (const auto &entry : m_properties)
        {
            const QString &key = entry.first;
            const auto optionalProp = dynamic_cast<const Optional *>(entry.second.get());
            const std::shared_ptr<const IValidator> validator =
                optionalProp != nullptr ? optionalProp->validator : entry.second;
            const QVariant fieldValue = map.value(key);

            if (optionalProp != nullptr && !fieldValue.isValid())
            {
                // 可缺省字段未提供：跳过校验。
                continue;
            }

            const std::variant<QVariant, ValidationError> validated = validator->validate(fieldValue);
            if (std::holds_alternative<ValidationError>(validated))
            {
                return ValidationError{QStringLiteral("Error in property '%1': %2")
                                           .arg(key, std::get<ValidationError>(validated).message)};
            }

            result.insert(key, std::get<QVariant>(validated));
        }

        return result;
    }

    IJSONSchema getJSONSchema() const override
    {
        QStringList requiredFields;
        IJSONSchemaMap schemaProperties;

        for (const auto &entry : m_properties)
        {
            const auto optionalProp = dynamic_cast<const Optional *>(entry.second.get());
            const std::shared_ptr<const IValidator> validator =
                optionalProp != nullptr ? optionalProp->validator : entry.second;
            schemaProperties.insert({entry.first, std::make_shared<IJSONSchema>(validator->getJSONSchema())});
            if (optionalProp == nullptr)
            {
                requiredFields.push_back(entry.first);
            }
        }

        IJSONSchema schema;
        schema.type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(QStringLiteral("object"));
        schema.properties = schemaProperties;
        if (!requiredFields.isEmpty())
        {
            schema.required = std::vector<QString>(requiredFields.begin(), requiredFields.end());
        }
        return schema;
    }

private:
    const std::map<QString, std::shared_ptr<const IValidator>> m_properties;
};

// 对位基准 validation.ts:195 vObj<T>(properties)。
inline std::shared_ptr<const ValidatorBase> vObj(std::map<QString, std::shared_ptr<const IValidator>> properties)
{
    return std::make_shared<const ObjValidator>(std::move(properties));
}

// 对位基准 validation.ts:197 ArrayValidator<T>（基准未导出）。
class ArrayValidator : public ValidatorBase
{
public:
    explicit ArrayValidator(std::shared_ptr<const IValidator> validator) : m_validator(std::move(validator)) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        if (content.typeId() != QMetaType::QVariantList)
        {
            return ValidationError{QStringLiteral("Expected array")};
        }

        const QVariantList list = content.toList();
        QVariantList result;
        result.reserve(list.size());
        for (int i = 0; i < list.size(); ++i)
        {
            const std::variant<QVariant, ValidationError> validated = m_validator->validate(list.at(i));
            if (std::holds_alternative<ValidationError>(validated))
            {
                return ValidationError{
                    QStringLiteral("Error in element %1: %2").arg(i).arg(std::get<ValidationError>(validated).message)};
            }
            result.push_back(std::get<QVariant>(validated));
        }

        return result;
    }

    IJSONSchema getJSONSchema() const override
    {
        IJSONSchema schema;
        schema.type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(QStringLiteral("array"));
        schema.items = std::variant<std::shared_ptr<IJSONSchema>, std::vector<std::shared_ptr<IJSONSchema>>>(
            std::make_shared<IJSONSchema>(m_validator->getJSONSchema()));
        return schema;
    }

private:
    const std::shared_ptr<const IValidator> m_validator;
};

// 对位基准 validation.ts:229 vArray<T>(validator)。
inline std::shared_ptr<const ValidatorBase> vArray(std::shared_ptr<const IValidator> validator)
{
    return std::make_shared<const ArrayValidator>(std::move(validator));
}

// 对位基准 validation.ts:235 TupleValidator<T>（基准未导出）。
class TupleValidator : public ValidatorBase
{
public:
    explicit TupleValidator(std::vector<std::shared_ptr<const IValidator>> validators)
        : m_validators(std::move(validators))
    {
    }

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        if (content.typeId() != QMetaType::QVariantList)
        {
            return ValidationError{QStringLiteral("Expected array")};
        }

        const QVariantList list = content.toList();
        if (static_cast<size_t>(list.size()) != m_validators.size())
        {
            return ValidationError{QStringLiteral("Expected tuple of length %1, but got %2")
                                       .arg(static_cast<qulonglong>(m_validators.size()))
                                       .arg(list.size())};
        }

        QVariantList result;
        result.reserve(list.size());
        for (size_t i = 0; i < m_validators.size(); ++i)
        {
            const std::variant<QVariant, ValidationError> validated =
                m_validators[i]->validate(list.at(static_cast<int>(i)));
            if (std::holds_alternative<ValidationError>(validated))
            {
                return ValidationError{QStringLiteral("Error in element %1: %2")
                                           .arg(static_cast<qulonglong>(i))
                                           .arg(std::get<ValidationError>(validated).message)};
            }
            result.push_back(std::get<QVariant>(validated));
        }

        return result;
    }

    IJSONSchema getJSONSchema() const override
    {
        std::vector<std::shared_ptr<IJSONSchema>> items;
        items.reserve(m_validators.size());
        for (const auto &validator : m_validators)
        {
            items.push_back(std::make_shared<IJSONSchema>(validator->getJSONSchema()));
        }

        IJSONSchema schema;
        schema.type = std::variant<JSONSchemaType, std::vector<JSONSchemaType>>(QStringLiteral("array"));
        schema.items =
            std::variant<std::shared_ptr<IJSONSchema>, std::vector<std::shared_ptr<IJSONSchema>>>(std::move(items));
        return schema;
    }

private:
    const std::vector<std::shared_ptr<const IValidator>> m_validators;
};

// 对位基准 validation.ts:271 vTuple<T>(...validators)。
inline std::shared_ptr<const ValidatorBase> vTuple(std::initializer_list<std::shared_ptr<const IValidator>> validators)
{
    return std::make_shared<const TupleValidator>(std::vector<std::shared_ptr<const IValidator>>(validators));
}

// 对位基准 validation.ts:275 UnionValidator<T>（基准未导出）。
class UnionValidator : public ValidatorBase
{
public:
    explicit UnionValidator(std::vector<std::shared_ptr<const IValidator>> validators)
        : m_validators(std::move(validators))
    {
    }

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        std::optional<ValidationError> lastError;
        for (const auto &validator : m_validators)
        {
            const std::variant<QVariant, ValidationError> validated = validator->validate(content);
            if (!std::holds_alternative<ValidationError>(validated))
            {
                return std::get<QVariant>(validated);
            }

            lastError = std::get<ValidationError>(validated);
        }

        // 基准为 `lastError!` 的非空断言：空列表属调用方错误，这里给出显式错误而不是未定义行为。
        if (!lastError.has_value())
        {
            return ValidationError{QStringLiteral("Expected one of: empty union")};
        }
        return *lastError;
    }

    IJSONSchema getJSONSchema() const override
    {
        std::vector<IJSONSchema> oneOf = mapFilter<std::shared_ptr<const IValidator>, IJSONSchema>(
            m_validators, [](const std::shared_ptr<const IValidator> &validator) -> std::optional<IJSONSchema> {
                if (dynamic_cast<const UndefinedValidator *>(validator.get()) != nullptr)
                {
                    return std::nullopt;
                }
                return validator->getJSONSchema();
            });

        IJSONSchema schema;
        schema.oneOf = std::vector<std::shared_ptr<IJSONSchema>>{};
        for (IJSONSchema &item : oneOf)
        {
            schema.oneOf->push_back(std::make_shared<IJSONSchema>(std::move(item)));
        }
        return schema;
    }

private:
    const std::vector<std::shared_ptr<const IValidator>> m_validators;
};

// 对位基准 validation.ts:307 vUnion<T>(...validators)。
inline std::shared_ptr<const ValidatorBase> vUnion(std::initializer_list<std::shared_ptr<const IValidator>> validators)
{
    return std::make_shared<const UnionValidator>(std::vector<std::shared_ptr<const IValidator>>(validators));
}

// 对位基准 validation.ts:311 EnumValidator<T>（基准未导出）。
class EnumValidator : public ValidatorBase
{
public:
    explicit EnumValidator(std::vector<QString> values) : m_values(std::move(values)) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        bool found = false;
        if (content.typeId() == QMetaType::QString)
        {
            const QString value = content.toString();
            found = std::find(m_values.begin(), m_values.end(), value) != m_values.end();
        }
        if (!found)
        {
            QStringList joined;
            for (const QString &value : m_values)
            {
                joined.push_back(value);
            }
            return ValidationError{QStringLiteral("Expected one of: %1").arg(joined.join(QStringLiteral(", ")))};
        }

        return content.toString();
    }

    IJSONSchema getJSONSchema() const override
    {
        IJSONSchema schema;
        std::vector<QVariant> values;
        values.reserve(m_values.size());
        for (const QString &value : m_values)
        {
            values.push_back(QVariant(value));
        }
        schema.enum_ = std::move(values);
        return schema;
    }

private:
    const std::vector<QString> m_values;
};

// 对位基准 validation.ts:331 vEnum<T>(...values)。
inline std::shared_ptr<const ValidatorBase> vEnum(std::initializer_list<QString> values)
{
    return std::make_shared<const EnumValidator>(std::vector<QString>(values));
}

// 对位基准 validation.ts:335 LiteralValidator<T>（基准未导出）。
class LiteralValidator : public ValidatorBase
{
public:
    explicit LiteralValidator(QString value) : m_value(std::move(value)) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        if (content.typeId() != QMetaType::QString || content.toString() != m_value)
        {
            return ValidationError{QStringLiteral("Expected: %1").arg(m_value)};
        }

        return content.toString();
    }

    IJSONSchema getJSONSchema() const override
    {
        IJSONSchema schema;
        schema.const_ = QVariant(m_value);
        return schema;
    }

private:
    const QString m_value;
};

// 对位基准 validation.ts:355 vLiteral<T>(value)。
inline std::shared_ptr<const ValidatorBase> vLiteral(QString value)
{
    return std::make_shared<const LiteralValidator>(std::move(value));
}

// 对位基准 validation.ts:359 LazyValidator<T>（基准未导出）。
class LazyValidator : public ValidatorBase
{
public:
    explicit LazyValidator(std::function<std::shared_ptr<const IValidator>()> fn) : m_fn(std::move(fn)) {}

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        return m_fn()->validate(content);
    }

    IJSONSchema getJSONSchema() const override { return m_fn()->getJSONSchema(); }

private:
    const std::function<std::shared_ptr<const IValidator>()> m_fn;
};

// 对位基准 validation.ts:373 vLazy<T>(fn)。
inline std::shared_ptr<const ValidatorBase> vLazy(std::function<std::shared_ptr<const IValidator>()> fn)
{
    return std::make_shared<const LazyValidator>(std::move(fn));
}

// 对位基准 validation.ts:377 UseRefSchemaValidator<T>（基准未导出）。
class UseRefSchemaValidator : public ValidatorBase
{
public:
    UseRefSchemaValidator(QString ref, std::shared_ptr<const IValidator> validator)
        : m_ref(std::move(ref)), m_validator(std::move(validator))
    {
    }

    std::variant<QVariant, ValidationError> validate(const QVariant &content) const override
    {
        return m_validator->validate(content);
    }

    IJSONSchema getJSONSchema() const override
    {
        IJSONSchema schema;
        schema.ref_ = m_ref;
        return schema;
    }

private:
    const QString m_ref;
    const std::shared_ptr<const IValidator> m_validator;
};

// 对位基准 validation.ts:394 vWithJsonSchemaRef<T>(ref, validator)。
inline std::shared_ptr<const ValidatorBase> vWithJsonSchemaRef(QString ref, std::shared_ptr<const IValidator> validator)
{
    return std::make_shared<const UseRefSchemaValidator>(std::move(ref), std::move(validator));
}

} // namespace nextpilot::plotscope::base
