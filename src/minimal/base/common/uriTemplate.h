/*---------------------------------------------------------------------------------------------
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *  Licensed under the MIT License. See License.txt in the project root for license information.
 *--------------------------------------------------------------------------------------------*/

// 对位基准 src/vs/base/common/uriTemplate.ts（VSCode 661626d0）。
//
// 承载取舍：
//  - IUriTemplateVariable / IUriTemplateComponent 两个 interface 落成同名 struct。
//  - `ReadonlyArray<IUriTemplateComponent | string>` 落成 std::variant<IUriTemplateComponent, QString>：
//    基准用 typeof 判定分支，本仓用 std::holds_alternative 判定，语义同一。
//  - `Record<string, unknown>` 落成 QVariantMap；JS 的 undefined/null/Array/object 分别对应
//    未定义或空 QVariant / QVariantList / QVariantMap。
//  - 语言关键字强制改名（基准名保留在注释里）：`template` → `template_`、`operator` → `operator_`。
//  - encodeURIComponent / encodeURI 是 JS 宿主全局函数，基准只调用不定义；本仓在匿名命名空间内
//    按 JS 语义补齐同名实现（保留集逐字符对齐），pctEncode 为基准自有函数，按原名承载。
//  - `for (const k in value)` 覆盖对象键的顺序：JS 按插入序，QVariantMap 按键升序，取值集合相同。
//  - `Array.from(str).slice(0, n)` 按码点截断，本仓按码点（代理对算一个）截断对齐。

#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVariant>
#include <QtCore/QVariantList>
#include <QtCore/QVariantMap>

#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include <QtCore/QRegularExpression>

namespace nextpilot::plotscope::base {

// 对位基准 uriTemplate.ts:6 IUriTemplateVariable。
struct IUriTemplateVariable
{
    bool explodable;
    QString name;
    bool optional;
    std::optional<int> prefixLength;
    bool repeatable;
};

// 对位基准 uriTemplate.ts:14 IUriTemplateComponent（基准未导出）。
struct IUriTemplateComponent
{
    QString expression;
    // 基准名 operator；operator 是 C++ 关键字，强制改名。
    QString operator_;
    std::vector<IUriTemplateVariable> variables;
};

namespace {

// 对位基准 uriTemplate.ts:289 pctEncode：encodeURIComponent 后把 ! ' ( ) * 再编码，
// 等价于只保留 RFC 3986 unreserved（ALPHA / DIGIT / - . _ ~）。
QString pctEncode(const QString &str);

} // namespace

// 对位基准 uriTemplate.ts:21 UriTemplate（RFC 6570 URI 模板）。
class UriTemplate
{
public:
    // 基准字段 template 是 C++ 关键字，强制改名。
    const QString template_;
    const std::vector<std::variant<IUriTemplateComponent, QString>> components;

    // 对位基准 UriTemplate.parse(template)。
    static UriTemplate parse(const QString &templateValue);

    // 对位基准 UriTemplate.resolve(variables)。
    QString resolve(const QVariantMap &variables) const;

private:
    UriTemplate(const QString &templateValue, std::vector<std::variant<IUriTemplateComponent, QString>> components)
        : template_(templateValue), components(std::move(components))
    {
    }

    // 对位基准 UriTemplate._isOperator(ch)。
    static bool _isOperator(const QString &ch);

    // 对位基准 UriTemplate._expand(comp, variables)。
    QString _expand(const IUriTemplateComponent &comp, const QVariantMap &variables) const;

    // 对位基准 UriTemplate._encode(str, reserved)。
    static QString _encode(const QString &str, bool reserved);

    // 对位基准 UriTemplate._formPair(k, v, named)。
    static QString _formPair(const QString &k, const QVariant &v, bool named);
};

namespace {

// 对位基准 pctEncode：对 str 的每个 UTF-8 字节做百分号编码，保留 unreserved。
inline QString pctEncode(const QString &str)
{
    const QByteArray utf8 = str.toUtf8();
    QString out;
    out.reserve(static_cast<int>(utf8.size()));
    for (const char ch : utf8)
    {
        const unsigned char uc = static_cast<unsigned char>(ch);
        const bool alphaNum = (uc >= 'A' && uc <= 'Z') || (uc >= 'a' && uc <= 'z') || (uc >= '0' && uc <= '9');
        const bool unreserved = alphaNum || uc == '-' || uc == '_' || uc == '.' || uc == '~';
        if (unreserved)
        {
            out += QLatin1Char(ch);
        }
        else
        {
            out += QStringLiteral("%") + QString::number(uc, 16).toUpper().rightJustified(2, QLatin1Char('0'));
        }
    }
    return out;
}

// 对位基准使用的 JS 宿主 encodeURIComponent：保留 unreserved 与 ! ' ( ) *。
inline QString encodeURIComponent(const QString &str)
{
    const QByteArray utf8 = str.toUtf8();
    QString out;
    out.reserve(static_cast<int>(utf8.size()));
    for (const char ch : utf8)
    {
        const unsigned char uc = static_cast<unsigned char>(ch);
        const bool alphaNum = (uc >= 'A' && uc <= 'Z') || (uc >= 'a' && uc <= 'z') || (uc >= '0' && uc <= '9');
        const bool keep = alphaNum || uc == '-' || uc == '_' || uc == '.' || uc == '!' || uc == '~' || uc == '*' ||
                          uc == '\'' || uc == '(' || uc == ')';
        if (keep)
        {
            out += QLatin1Char(ch);
        }
        else
        {
            out += QStringLiteral("%") + QString::number(uc, 16).toUpper().rightJustified(2, QLatin1Char('0'));
        }
    }
    return out;
}

// 对位基准使用的 JS 宿主 encodeURI：encodeURIComponent 保留集之外再保留 URI 保留字。
inline QString encodeURI(const QString &str)
{
    const QByteArray utf8 = str.toUtf8();
    QString out;
    out.reserve(static_cast<int>(utf8.size()));
    for (const char ch : utf8)
    {
        const unsigned char uc = static_cast<unsigned char>(ch);
        const bool alphaNum = (uc >= 'A' && uc <= 'Z') || (uc >= 'a' && uc <= 'z') || (uc >= '0' && uc <= '9');
        const bool keep = alphaNum || uc == '-' || uc == '_' || uc == '.' || uc == '!' || uc == '~' || uc == '*' ||
                          uc == '\'' || uc == '(' || uc == ')' || uc == ';' || uc == '/' || uc == '?' || uc == ':' ||
                          uc == '@' || uc == '&' || uc == '=' || uc == '+' || uc == '$' || uc == ',' || uc == '#';
        if (keep)
        {
            out += QLatin1Char(ch);
        }
        else
        {
            out += QStringLiteral("%") + QString::number(uc, 16).toUpper().rightJustified(2, QLatin1Char('0'));
        }
    }
    return out;
}

// 对位基准 `Array.from(str).slice(0, n).join('')`：按码点截断（代理对算一个）。
inline QString takeCodePoints(const QString &str, int count)
{
    QString out;
    out.reserve(str.size());
    int taken = 0;
    for (int i = 0; i < str.size() && taken < count; ++i)
    {
        const QChar ch = str.at(i);
        out += ch;
        if (ch.isHighSurrogate() && i + 1 < str.size() && str.at(i + 1).isLowSurrogate())
        {
            out += str.at(++i);
        }
        ++taken;
    }
    return out;
}

// 对位基准 `v.replace(/=\s*$/, '')`：仅当末尾为 '=' 且其后只有空白时才丢弃该 '='。
inline QString stripTrailingAssign(const QString &value)
{
    int end = value.size();
    while (end > 0 && value.at(end - 1).isSpace())
    {
        --end;
    }
    if (end > 0 && value.at(end - 1) == QLatin1Char('='))
    {
        return value.left(end - 1);
    }
    return value;
}

} // namespace

// 对位基准 uriTemplate.ts:57 UriTemplate.parse(template)。
inline UriTemplate UriTemplate::parse(const QString &templateValue)
{
    std::vector<std::variant<IUriTemplateComponent, QString>> components;
    const QRegularExpression regex(QStringLiteral("\\{([^{}]+)\\}"));
    int lastPos = 0;
    QRegularExpressionMatchIterator it = regex.globalMatch(templateValue);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        components.emplace_back(templateValue.mid(lastPos, match.capturedStart(0) - lastPos));
        lastPos = match.capturedEnd(0);

        const QString inner = match.captured(1);
        // 转义括号：'{{' 与 '}}' 按字面量处理，不当作表达式。
        if ((match.capturedStart(0) > 0 && templateValue.at(match.capturedStart(0) - 1) == QLatin1Char('{')) ||
            (lastPos < templateValue.size() && templateValue.at(lastPos) == QLatin1Char('}')))
        {
            components.emplace_back(inner);
            continue;
        }

        QString operatorValue;
        QString rest = inner;
        if (!rest.isEmpty() && _isOperator(rest.at(0)))
        {
            operatorValue = rest.at(0);
            rest = rest.mid(1);
        }
        std::vector<IUriTemplateVariable> variables;
        const QStringList specs = rest.split(QLatin1Char(','));
        for (QString name : specs)
        {
            bool explodable = false;
            bool repeatable = false;
            std::optional<int> prefixLength;
            bool optional = false;
            if (name.endsWith(QLatin1Char('*')))
            {
                explodable = true;
                repeatable = true;
                name.chop(1);
            }
            const QRegularExpression prefixRegex(QStringLiteral("^(.*?):(\\d+)$"));
            const QRegularExpressionMatch prefixMatch = prefixRegex.match(name);
            if (prefixMatch.hasMatch())
            {
                name = prefixMatch.captured(1);
                prefixLength = prefixMatch.captured(2).toInt();
            }
            if (name.endsWith(QLatin1Char('?')))
            {
                optional = true;
                name.chop(1);
            }
            variables.push_back(IUriTemplateVariable{explodable, name, optional, prefixLength, repeatable});
        }
        components.push_back(IUriTemplateComponent{match.captured(0), operatorValue, variables});
    }
    components.emplace_back(templateValue.mid(lastPos));

    return UriTemplate(templateValue, components);
}

// 对位基准 uriTemplate.ts:110 UriTemplate._operators / _isOperator。
inline bool UriTemplate::_isOperator(const QString &ch)
{
    static const QString operators = QStringLiteral("+#./;?&");
    return operators.contains(ch);
}

// 对位基准 uriTemplate.ts:116 UriTemplate.resolve(variables)。
inline QString UriTemplate::resolve(const QVariantMap &variables) const
{
    QString result;
    for (const auto &comp : components)
    {
        if (std::holds_alternative<QString>(comp))
        {
            result += std::get<QString>(comp);
        }
        else
        {
            result += _expand(std::get<IUriTemplateComponent>(comp), variables);
        }
    }
    return result;
}

// 对位基准 uriTemplate.ts:128 UriTemplate._expand(comp, variables)。
inline QString UriTemplate::_expand(const IUriTemplateComponent &comp, const QVariantMap &variables) const
{
    const QString &op = comp.operator_;
    const std::vector<IUriTemplateVariable> &varSpecs = comp.variables;
    if (varSpecs.empty())
    {
        return comp.expression;
    }
    QStringList vals;
    const bool isNamed = op == QLatin1Char(';') || op == QLatin1Char('?') || op == QLatin1Char('&');
    const bool isReserved = op == QLatin1Char('+') || op == QLatin1Char('#');
    const bool isFragment = op == QLatin1Char('#');
    const bool isLabel = op == QLatin1Char('.');
    const bool isPath = op == QLatin1Char('/');
    const bool isForm = op == QLatin1Char('?');
    const bool isFormCont = op == QLatin1Char('&');
    const bool isParam = op == QLatin1Char(';');

    QString prefix;
    if (op == QLatin1Char('+'))
    {
        prefix = QString();
    }
    else if (op == QLatin1Char('#'))
    {
        prefix = QStringLiteral("#");
    }
    else if (op == QLatin1Char('.'))
    {
        prefix = QStringLiteral(".");
    }
    else if (op == QLatin1Char('/'))
    {
        prefix = QString();
    }
    else if (op == QLatin1Char(';'))
    {
        prefix = QStringLiteral(";");
    }
    else if (op == QLatin1Char('?'))
    {
        prefix = QStringLiteral("?");
    }
    else if (op == QLatin1Char('&'))
    {
        prefix = QStringLiteral("&");
    }

    for (const IUriTemplateVariable &v : varSpecs)
    {
        const bool defined = variables.contains(v.name);
        const QVariant value = variables.value(v.name);
        const bool isNullish = !defined || !value.isValid() || value.isNull();
        const bool isArray = value.typeId() == QMetaType::QVariantList;
        const QVariantList arrayValue = isArray ? value.toList() : QVariantList();
        if (isNullish || (isArray && arrayValue.isEmpty()))
        {
            if (isParam)
            {
                if (defined && (value.isNull() || !value.isValid()))
                {
                    vals.push_back(v.name);
                }
                continue;
            }
            if (isForm || isFormCont)
            {
                if (defined)
                {
                    vals.push_back(_formPair(v.name, QString(), isNamed));
                }
                continue;
            }
            continue;
        }
        if (value.typeId() == QMetaType::QVariantMap)
        {
            const QVariantMap mapValue = value.toMap();
            if (v.explodable)
            {
                QStringList pairs;
                for (auto it = mapValue.constBegin(); it != mapValue.constEnd(); ++it)
                {
                    const QString thisVal = it.value().toString();
                    if (isParam)
                    {
                        pairs.push_back(it.key() + QStringLiteral("=") + thisVal);
                    }
                    else if (isForm || isFormCont)
                    {
                        pairs.push_back(it.key() + QStringLiteral("=") + thisVal);
                    }
                    else if (isLabel)
                    {
                        pairs.push_back(it.key() + QStringLiteral("=") + thisVal);
                    }
                    else if (isPath)
                    {
                        pairs.push_back(QStringLiteral("/") + it.key() + QStringLiteral("=") +
                                        _encode(thisVal, isReserved));
                    }
                    else
                    {
                        pairs.push_back(it.key() + QStringLiteral("=") + _encode(thisVal, isReserved));
                    }
                }
                if (isLabel)
                {
                    vals.push_back(pairs.join(QLatin1Char('.')));
                }
                else if (isPath)
                {
                    vals.push_back(pairs.join(QString()));
                }
                else if (isParam)
                {
                    vals.push_back(pairs.join(QLatin1Char(';')));
                }
                else if (isForm || isFormCont)
                {
                    vals.push_back(pairs.join(QLatin1Char('&')));
                }
                else
                {
                    vals.push_back(pairs.join(QLatin1Char(',')));
                }
            }
            else
            {
                // 非 explode：按 k1,v1,k2,v2,... 平铺后赋给变量名。
                QStringList pairs;
                for (auto it = mapValue.constBegin(); it != mapValue.constEnd(); ++it)
                {
                    pairs.push_back(it.key());
                    pairs.push_back(it.value().toString());
                }
                const QString joined = pairs.join(QLatin1Char(','));
                if (isLabel)
                {
                    vals.push_back(joined);
                }
                else if (isParam || isForm || isFormCont)
                {
                    vals.push_back(v.name + QStringLiteral("=") + joined);
                }
                else
                {
                    vals.push_back(joined);
                }
            }
            continue;
        }
        if (isArray)
        {
            if (v.explodable)
            {
                if (isLabel)
                {
                    QStringList parts;
                    for (const QVariant &item : arrayValue)
                    {
                        parts.push_back(item.toString());
                    }
                    vals.push_back(parts.join(QLatin1Char('.')));
                }
                else if (isPath)
                {
                    QString joined;
                    for (const QVariant &item : arrayValue)
                    {
                        joined += QStringLiteral("/") + _encode(item.toString(), isReserved);
                    }
                    vals.push_back(joined);
                }
                else if (isParam)
                {
                    QStringList parts;
                    for (const QVariant &item : arrayValue)
                    {
                        parts.push_back(v.name + QStringLiteral("=") + item.toString());
                    }
                    vals.push_back(parts.join(QLatin1Char(';')));
                }
                else if (isForm || isFormCont)
                {
                    QStringList parts;
                    for (const QVariant &item : arrayValue)
                    {
                        parts.push_back(v.name + QStringLiteral("=") + item.toString());
                    }
                    vals.push_back(parts.join(QLatin1Char('&')));
                }
                else
                {
                    QStringList parts;
                    for (const QVariant &item : arrayValue)
                    {
                        parts.push_back(_encode(item.toString(), isReserved));
                    }
                    vals.push_back(parts.join(QLatin1Char(',')));
                }
            }
            else
            {
                QStringList rawParts;
                QStringList encodedParts;
                for (const QVariant &item : arrayValue)
                {
                    rawParts.push_back(item.toString());
                    encodedParts.push_back(_encode(item.toString(), isReserved));
                }
                if (isLabel)
                {
                    vals.push_back(rawParts.join(QLatin1Char(',')));
                }
                else if (isParam)
                {
                    vals.push_back(v.name + QStringLiteral("=") + rawParts.join(QLatin1Char(',')));
                }
                else if (isForm || isFormCont)
                {
                    vals.push_back(v.name + QStringLiteral("=") + rawParts.join(QLatin1Char(',')));
                }
                else
                {
                    vals.push_back(encodedParts.join(QLatin1Char(',')));
                }
            }
            continue;
        }
        QString str = value.toString();
        if (v.prefixLength.has_value())
        {
            str = takeCodePoints(str, *v.prefixLength);
        }
        // 简单展开时连 ! 也要编码（只有 + 与 # 视为保留）。
        const QString enc = _encode(str, op == QLatin1Char('+') || op == QLatin1Char('#'));
        if (isParam)
        {
            vals.push_back(v.name + QStringLiteral("=") + enc);
        }
        else if (isForm || isFormCont)
        {
            vals.push_back(v.name + QStringLiteral("=") + enc);
        }
        else if (isLabel)
        {
            vals.push_back(enc);
        }
        else if (isPath)
        {
            vals.push_back(QStringLiteral("/") + enc);
        }
        else
        {
            vals.push_back(enc);
        }
    }

    QString joined;
    if (isLabel)
    {
        // 丢弃缺失值，避免留下尾随点。
        QStringList filtered;
        for (const QString &value : vals)
        {
            if (!value.isEmpty())
            {
                filtered.push_back(value);
            }
        }
        joined = filtered.isEmpty() ? QString() : prefix + filtered.join(QLatin1Char('.'));
    }
    else if (isPath)
    {
        // 丢弃 undefined/null 产生的空段。
        QStringList filtered;
        for (const QString &value : vals)
        {
            if (!value.isEmpty())
            {
                filtered.push_back(value);
            }
        }
        joined = filtered.isEmpty() ? QString() : filtered.join(QString());
        if (!joined.isEmpty() && !joined.startsWith(QLatin1Char('/')))
        {
            joined = QStringLiteral("/") + joined;
        }
    }
    else if (isParam)
    {
        // 值为空串时只追加 ;name。
        if (vals.isEmpty())
        {
            joined = QString();
        }
        else
        {
            QStringList parts;
            for (const QString &value : vals)
            {
                parts.push_back(stripTrailingAssign(value));
            }
            joined = prefix + parts.join(QLatin1Char(';'));
        }
    }
    else if (isForm)
    {
        joined = vals.isEmpty() ? QString() : prefix + vals.join(QLatin1Char('&'));
    }
    else if (isFormCont)
    {
        joined = vals.isEmpty() ? QString() : prefix + vals.join(QLatin1Char('&'));
    }
    else if (isFragment)
    {
        joined = prefix + vals.join(QLatin1Char(','));
    }
    else if (isReserved)
    {
        joined = vals.join(QLatin1Char(','));
    }
    else
    {
        joined = vals.join(QLatin1Char(','));
    }
    return joined;
}

// 对位基准 uriTemplate.ts:279 UriTemplate._encode(str, reserved)。
inline QString UriTemplate::_encode(const QString &str, bool reserved)
{
    return reserved ? encodeURI(str) : pctEncode(str);
}

// 对位基准 uriTemplate.ts:283 UriTemplate._formPair(k, v, named)。
inline QString UriTemplate::_formPair(const QString &k, const QVariant &v, bool named)
{
    return named ? k + QStringLiteral("=") + encodeURIComponent(v.toString()) : encodeURIComponent(v.toString());
}

} // namespace nextpilot::plotscope::base
