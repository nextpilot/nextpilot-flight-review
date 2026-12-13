#include "platform/configuration/common/preferencesValidation.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>

namespace nextpilot::plotscope::configuration {

namespace {

// 对位 preferencesValidation.ts isNullOrEmpty：空串或 null/undefined。
bool isNullOrEmpty(const QJsonValue &value)
{
    if (value.isUndefined() || value.isNull())
        return true;
    return value.isString() && value.toString().isEmpty();
}

// 对位 preferencesValidation.ts toRegExp：解析失败兜底为匹配任意（/.*/），
// 避免一条坏正则把整个设置页渲染成空白。
QRegularExpression toRegExp(const QString &pattern)
{
    const QRegularExpression re(pattern);
    if (re.isValid())
        return re;
    return QRegularExpression(QStringLiteral(".*"));
}

QString numberToString(double v) { return QString::number(v, 'g', 15); }

} // namespace

PreferenceValidator::PreferenceValidator(const workbench::IConfigurationPropertySchema &prop) : m_prop(prop) {}

QString PreferenceValidator::validate(const QJsonValue &value) const
{
    QStringList errors;

    const QString type = m_prop.type;

    // 对位基准 prop.type === 'boolean' 的类型守卫：非 true/false 报错。
    if (type == QLatin1String("boolean") && !isNullOrEmpty(value) && !value.isBool())
        errors.append(QStringLiteral("Incorrect type. Expected \"boolean\"."));

    // 对位基准 isNumeric 分支：number 且非布尔、非数组、可转数值。
    if (type == QLatin1String("number"))
    {
        if (isNullOrEmpty(value) || value.isBool() || value.isArray() || !value.isDouble())
        {
            errors.append(QStringLiteral("Value must be a number."));
        }
        else
        {
            const double num = value.toDouble();
            // 对位 getNumericValidators：maximum / minimum（本仓 schema 以 hasMaximum/hasMinimum 区分未给）。
            if (m_prop.hasMaximum && !(num <= m_prop.maximum))
                errors.append(
                    QStringLiteral("Value must be less than or equal to %1.").arg(numberToString(m_prop.maximum)));
            if (m_prop.hasMinimum && !(num >= m_prop.minimum))
                errors.append(
                    QStringLiteral("Value must be greater than or equal to %1.").arg(numberToString(m_prop.minimum)));
        }
    }

    // 对位基准 prop.type === 'string' 分支：类型检查 → pattern / enum 校验。
    if (type == QLatin1String("string"))
    {
        if (!value.isString())
        {
            errors.append(QStringLiteral("Incorrect type. Expected \"string\"."));
        }
        else
        {
            const QString str = value.toString();
            if (!m_prop.pattern.isEmpty() && !toRegExp(m_prop.pattern).match(str).hasMatch())
                errors.append(QStringLiteral("Value must match regex `%1`.").arg(m_prop.pattern));
            // 对位 getStringValidators 的 enum 校验：值须在 enumValues 内。
            if (!m_prop.enumValues.isEmpty() && !m_prop.enumValues.contains(str))
                errors.append(QStringLiteral("Value is not accepted. Valid values: %1.")
                                  .arg(m_prop.enumValues.join(QLatin1String(", "))));
        }
    }

    if (errors.isEmpty())
        return {};
    return errors.join(QLatin1Char(' '));
}

QString PreferenceValidator::invalidTypeError(const QJsonValue &value, const QString &type)
{
    if (type.isEmpty())
        return {};

    bool ok = false;
    if (type == QLatin1String("boolean"))
        ok = value.isBool();
    else if (type == QLatin1String("object"))
        ok = value.isObject();
    else if (type == QLatin1String("null"))
        ok = value.isNull();
    else if (type == QLatin1String("array"))
        ok = value.isArray();
    else if (type == QLatin1String("string"))
        ok = value.isString();
    else if (type == QLatin1String("number") || type == QLatin1String("integer"))
        ok = value.isDouble();
    else
        ok = true; // 未知类型：基准 valueValidatesAsType 默认返回 true

    if (ok)
        return {};

    // 对位基准文案：expected {0} 为 JSON.stringify(type)（字符串带引号）。
    return QStringLiteral("Setting has an invalid type, expected \"%1\". Fix in JSON.").arg(type);
}

} // namespace nextpilot::plotscope::configuration
