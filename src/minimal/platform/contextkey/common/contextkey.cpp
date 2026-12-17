#include "contextkey.h"

#include <QHash>
#include <QMetaType>
#include <QRegularExpression>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <vector>

namespace nextpilot::plotscope::commands {

enum class Op
{
    And,
    Or,
    Not,
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
    In,
    NotIn,
    Regex,
    NotRegex,
    Literal,
    Key,
};

struct ContextKeyNode;
using ContextKeyNodePtr = std::shared_ptr<const ContextKeyNode>;

// when 表达式树节点（实现细节，public 头里只有前置声明）。
struct ContextKeyNode
{
    Op op = Op::Literal;
    QString text;     // Key 的键名 / 字符串字面量 / 正则源
    QVariant literal; // 数字/布尔/字符串字面量
    std::shared_ptr<QRegularExpression> regex;
    std::vector<ContextKeyNodePtr> kids;
    std::vector<QVariant> list; // in 右侧集合
};

namespace {

using Node = ContextKeyNode;
using NodePtr = ContextKeyNodePtr;

// ---- 词法 ----

enum class TokenKind
{
    End,
    Identifier,
    String,
    Number,
    True,
    False,
    And,
    Or,
    Not,
    In,
    LParen,
    RParen,
    Comma,
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
    Regex,
};

struct Token
{
    TokenKind kind = TokenKind::End;
    QString text;
};

class Lexer
{
public:
    explicit Lexer(QString source) : m_source(std::move(source)) {}

    Token next()
    {
        skipSpace();
        if (m_pos >= m_source.size())
            return {};
        const QChar c = m_source.at(m_pos);

        if (c == '(')
        {
            ++m_pos;
            return {TokenKind::LParen};
        }
        if (c == ')')
        {
            ++m_pos;
            return {TokenKind::RParen};
        }
        if (c == ',')
        {
            ++m_pos;
            return {TokenKind::Comma};
        }

        if (c == '&' && peek(1) == '&')
        {
            m_pos += 2;
            return {TokenKind::And};
        }
        if (c == '|' && peek(1) == '|')
        {
            m_pos += 2;
            return {TokenKind::Or};
        }
        if (c == '!' && peek(1) == '=')
        {
            m_pos += 2;
            return {TokenKind::Ne};
        }
        if (c == '!')
        {
            ++m_pos;
            return {TokenKind::Not};
        }
        if (c == '=' && peek(1) == '=')
        {
            m_pos += 2;
            return {TokenKind::Eq};
        }
        if (c == '=' && peek(1) == '~')
        {
            m_pos += 2;
            return {TokenKind::Regex};
        }
        if (c == '<' && peek(1) == '=')
        {
            m_pos += 2;
            return {TokenKind::Le};
        }
        if (c == '>' && peek(1) == '=')
        {
            m_pos += 2;
            return {TokenKind::Ge};
        }
        if (c == '<')
        {
            ++m_pos;
            return {TokenKind::Lt};
        }
        if (c == '>')
        {
            ++m_pos;
            return {TokenKind::Gt};
        }

        if (c == '"' || c == '\'')
            return string(c);

        if (c.isLetter() || c == '_')
        {
            const int start = m_pos;
            while (m_pos < m_source.size())
            {
                const QChar k = m_source.at(m_pos);
                if (!(k.isLetterOrNumber() || k == '_' || k == '.' || k == ':' || k == '-'))
                    break;
                ++m_pos;
            }
            const QString word = m_source.mid(start, m_pos - start);
            if (word == QLatin1String("true"))
                return {TokenKind::True};
            if (word == QLatin1String("false"))
                return {TokenKind::False};
            if (word == QLatin1String("in"))
                return {TokenKind::In};
            if (word == QLatin1String("not"))
                return {TokenKind::Not};
            return {TokenKind::Identifier, word};
        }

        if (c.isDigit() || c == '-' || c == '+')
        {
            const int start = m_pos;
            if (c == '-' || c == '+')
                ++m_pos;
            bool seenDot = false;
            while (m_pos < m_source.size())
            {
                const QChar k = m_source.at(m_pos);
                if (k.isDigit())
                {
                    ++m_pos;
                    continue;
                }
                if (k == '.' && !seenDot)
                {
                    seenDot = true;
                    ++m_pos;
                    continue;
                }
                break;
            }
            const QString num = m_source.mid(start, m_pos - start);
            bool okNum = false;
            num.toDouble(&okNum);
            if (okNum)
                return {TokenKind::Number, num};
            m_pos = start;
        }

        // 未知字符：吞掉，交给上层判为解析失败。
        ++m_pos;
        return {TokenKind::Identifier, QString()};
    }

private:
    QChar peek(int offset) const
    {
        const int at = m_pos + offset;
        return at < m_source.size() ? m_source.at(at) : QChar();
    }

    void skipSpace()
    {
        while (m_pos < m_source.size() && m_source.at(m_pos).isSpace())
            ++m_pos;
    }

    Token string(QChar quote)
    {
        ++m_pos;
        const int start = m_pos;
        QString out;
        while (m_pos < m_source.size())
        {
            const QChar c = m_source.at(m_pos);
            if (c == quote)
                break;
            if (c == '\\' && m_pos + 1 < m_source.size())
            {
                ++m_pos;
                out.append(m_source.at(m_pos));
                ++m_pos;
                continue;
            }
            out.append(c);
            ++m_pos;
        }
        if (m_pos >= m_source.size())
        {
            // 引号没闭合
            m_error = QStringLiteral("字符串缺少结束引号");
            return {TokenKind::Identifier, QString()};
        }
        ++m_pos;
        Q_UNUSED(start);
        return {TokenKind::String, out};
    }

public:
    QString error() const { return m_error; }

private:
    QString m_source;
    int m_pos = 0;
    QString m_error;
};

class Parser
{
public:
    explicit Parser(QString source) : m_lexer(std::move(source)) { advance(); }

    NodePtr parse()
    {
        NodePtr node = parseOr();
        if (!m_ok)
            return nullptr;
        if (m_current.kind != TokenKind::End)
        {
            fail(QStringLiteral("表达式末尾有多余内容"));
            return nullptr;
        }
        return node;
    }

    QString error() const { return m_error; }

private:
    NodePtr parseOr()
    {
        NodePtr left = parseAnd();
        while (m_ok && m_current.kind == TokenKind::Or)
        {
            advance();
            NodePtr right = parseAnd();
            if (!m_ok)
                return nullptr;
            auto node = std::make_shared<Node>();
            node->op = Op::Or;
            node->kids = {left, right};
            left = node;
        }
        return left;
    }

    NodePtr parseAnd()
    {
        NodePtr left = parseUnary();
        while (m_ok && m_current.kind == TokenKind::And)
        {
            advance();
            NodePtr right = parseUnary();
            if (!m_ok)
                return nullptr;
            auto node = std::make_shared<Node>();
            node->op = Op::And;
            node->kids = {left, right};
            left = node;
        }
        return left;
    }

    NodePtr parseUnary()
    {
        if (m_current.kind == TokenKind::Not)
        {
            advance();
            // 前缀 not 只作一元否定；"not in" / "not =~" 的后缀形式在 parseComparison 里处理。
            NodePtr inner = parseUnary();
            if (!m_ok)
                return nullptr;
            auto node = std::make_shared<Node>();
            node->op = Op::Not;
            node->kids = {inner};
            return node;
        }
        return parseComparison(false);
    }

    NodePtr parseComparison(bool /*negate*/ = false)
    {
        NodePtr left = parsePrimaryValue();
        if (!m_ok)
            return nullptr;

        Op op = Op::Literal;
        bool matched = true;
        switch (m_current.kind)
        {
            case TokenKind::Eq: op = Op::Eq; break;
            case TokenKind::Ne: op = Op::Ne; break;
            case TokenKind::Lt: op = Op::Lt; break;
            case TokenKind::Le: op = Op::Le; break;
            case TokenKind::Gt: op = Op::Gt; break;
            case TokenKind::Ge: op = Op::Ge; break;
            case TokenKind::In: op = Op::In; break;
            case TokenKind::Regex: op = Op::Regex; break;
            default: matched = false; break;
        }

        // 后缀形式 "x not in (...)" / "x not =~ "...""：not 出现在左值之后。
        if (!matched && m_current.kind == TokenKind::Not)
        {
            advance();
            if (m_current.kind == TokenKind::In)
            {
                op = Op::NotIn;
                matched = true;
            }
            else if (m_current.kind == TokenKind::Regex)
            {
                op = Op::NotRegex;
                matched = true;
            }
            else
            {
                fail(QStringLiteral("not 之后只能跟 in 或 =~"));
                return nullptr;
            }
        }

        if (!matched)
            return left;
        advance();

        if (op == Op::In || op == Op::NotIn)
            return makeIn(left, op);

        NodePtr right = parsePrimaryValue();
        if (!m_ok)
            return nullptr;

        if (op == Op::Regex || op == Op::NotRegex)
        {
            // 右侧必须是字符串字面量或键；编译成正则节点。
            QString pattern;
            if (right->op == Op::Literal)
                pattern = right->literal.toString();
            if (pattern.isEmpty())
            {
                fail(QStringLiteral("=~ 右侧必须是字符串"));
                return nullptr;
            }
            auto node = std::make_shared<Node>();
            node->op = op;
            node->kids = {left};
            node->regex = std::make_shared<QRegularExpression>(pattern);
            if (!node->regex->isValid())
                fail(QStringLiteral("正则无效: ") + pattern);
            return node;
        }

        auto node = std::make_shared<Node>();
        node->op = op;
        node->kids = {left, right};
        return node;
    }

    NodePtr makeIn(NodePtr left, Op op)
    {
        auto node = std::make_shared<Node>();
        node->op = op;
        node->kids = {left};

        if (m_current.kind == TokenKind::LParen)
        {
            advance();
            if (m_current.kind == TokenKind::RParen)
            {
                advance();
                return node; // 空集合：in 恒假
            }
            while (m_ok)
            {
                NodePtr item = parsePrimaryValue();
                if (!m_ok)
                    return nullptr;
                if (item->op != Op::Literal)
                {
                    fail(QStringLiteral("in 右侧只接受字面量"));
                    return nullptr;
                }
                node->list.push_back(item->literal);
                if (m_current.kind == TokenKind::Comma)
                {
                    advance();
                    continue;
                }
                break;
            }
            if (m_current.kind != TokenKind::RParen)
            {
                fail(QStringLiteral("in 集合缺少右括号"));
                return nullptr;
            }
            advance();
            return node;
        }

        NodePtr single = parsePrimaryValue();
        if (!m_ok)
            return nullptr;
        if (single->op != Op::Literal)
        {
            fail(QStringLiteral("in 右侧只接受字面量或集合"));
            return nullptr;
        }
        node->list.push_back(single->literal);
        return node;
    }

    NodePtr parsePrimaryValue()
    {
        switch (m_current.kind)
        {
            case TokenKind::LParen: {
                advance();
                NodePtr inner = parseOr();
                if (!m_ok)
                    return nullptr;
                if (m_current.kind != TokenKind::RParen)
                {
                    fail(QStringLiteral("缺少右括号"));
                    return nullptr;
                }
                advance();
                return inner;
            }
            case TokenKind::String:
            case TokenKind::Number:
            case TokenKind::True:
            case TokenKind::False: {
                auto node = std::make_shared<Node>();
                node->op = Op::Literal;
                if (m_current.kind == TokenKind::String)
                    node->literal = m_current.text;
                else if (m_current.kind == TokenKind::Number)
                    node->literal = m_current.text.toDouble();
                else
                    node->literal = (m_current.kind == TokenKind::True);
                node->text = m_current.text;
                advance();
                return node;
            }
            case TokenKind::Identifier: {
                auto node = std::make_shared<Node>();
                node->op = Op::Key;
                node->text = m_current.text;
                advance();
                return node;
            }
            default: fail(QStringLiteral("需要一个值，实际为: ") + tokenName(m_current.kind)); return nullptr;
        }
    }

    static QString tokenName(TokenKind kind)
    {
        switch (kind)
        {
            case TokenKind::End: return QStringLiteral("<结尾>");
            case TokenKind::LParen: return QStringLiteral("(");
            case TokenKind::RParen: return QStringLiteral(")");
            case TokenKind::Comma: return QStringLiteral(",");
            case TokenKind::And: return QStringLiteral("&&");
            case TokenKind::Or: return QStringLiteral("||");
            default: return QStringLiteral("<token>");
        }
    }

    void advance()
    {
        m_current = m_lexer.next();
        if (!m_lexer.error().isEmpty() && m_ok)
            fail(m_lexer.error());
    }

    void fail(const QString &message)
    {
        if (m_ok)
        {
            m_ok = false;
            m_error = message;
        }
    }

    Lexer m_lexer;
    Token m_current;
    bool m_ok = true;
    QString m_error;
};

// ---- 求值 ----

bool asNumber(const QVariant &value, double *out)
{
    if (!value.isValid())
        return false;
    switch (value.typeId())
    {
        case QMetaType::Bool: return false;
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
        case QMetaType::Double:
        case QMetaType::Float: *out = value.toDouble(); return true;
        default: break;
    }
    if (value.typeId() == QMetaType::QString)
    {
        bool okNum = false;
        const double parsed = value.toString().toDouble(&okNum);
        if (okNum)
        {
            *out = parsed;
            return true;
        }
    }
    return false;
}

int compareVariants(const QVariant &lhs, const QVariant &rhs)
{
    double a = 0.0;
    double b = 0.0;
    if (asNumber(lhs, &a) && asNumber(rhs, &b))
        return a < b ? -1 : (a > b ? 1 : 0);
    // 字符串比较忽略大小写（与 VS Code 的键值比较口径一致）。
    return QString::compare(lhs.toString(), rhs.toString(), Qt::CaseInsensitive);
}

bool sameValue(const QVariant &lhs, const QVariant &rhs)
{
    if (!lhs.isValid() || !rhs.isValid())
        return false;
    if (lhs.typeId() == QMetaType::Bool || rhs.typeId() == QMetaType::Bool)
        return lhs.toBool() == rhs.toBool();
    return compareVariants(lhs, rhs) == 0;
}

QList<QVariant> expandList(const QVariant &value)
{
    QList<QVariant> out;
    if (value.typeId() == QMetaType::QVariantList)
    {
        for (const QVariant &v : value.toList())
            out.push_back(v);
        return out;
    }
    if (value.typeId() == QMetaType::QStringList)
    {
        for (const QString &s : value.toStringList())
            out.push_back(s);
        return out;
    }
    out.push_back(value);
    return out;
}

bool evalNode(const Node &node, const IContextKeyService &context);

QVariant evalValue(const Node &node, const IContextKeyService &context)
{
    if (node.op == Op::Literal)
        return node.literal;
    if (node.op == Op::Key)
    {
        // 键本身可以带括号分组（如 (a || b) 已被 parsePrimaryValue 折成布尔节点），此处只取键值。
        return context.getValue(node.text);
    }
    if (node.op == Op::Not)
        return !evalNode(*node.kids.front(), context);
    return evalNode(node, context); // 布尔子表达式当作 QVariant(bool)
}

bool evalNode(const Node &node, const IContextKeyService &context)
{
    switch (node.op)
    {
        case Op::Literal:
            if (node.literal.typeId() == QMetaType::Bool)
                return node.literal.toBool();
            if (node.literal.typeId() == QMetaType::Double)
                return std::abs(node.literal.toDouble()) > 0.0;
            return !node.literal.toString().isEmpty();

        case Op::Key: {
            const QVariant v = context.getValue(node.text);
            if (!v.isValid())
                return false;
            if (v.typeId() == QMetaType::Bool)
                return v.toBool();
            double num = 0.0;
            if (asNumber(v, &num))
                return std::abs(num) > 0.0;
            return !v.toString().isEmpty();
        }

        case Op::Not: return !evalNode(*node.kids.front(), context);

        case Op::And: return evalNode(*node.kids[0], context) && evalNode(*node.kids[1], context);

        case Op::Or: return evalNode(*node.kids[0], context) || evalNode(*node.kids[1], context);

        case Op::Eq: return sameValue(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context));

        case Op::Ne: return !sameValue(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context));

        case Op::Lt: return compareVariants(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context)) < 0;
        case Op::Le: return compareVariants(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context)) <= 0;
        case Op::Gt: return compareVariants(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context)) > 0;
        case Op::Ge: return compareVariants(evalValue(*node.kids[0], context), evalValue(*node.kids[1], context)) >= 0;

        case Op::In:
        case Op::NotIn: {
            bool hit = false;
            for (const QVariant &candidate : expandList(evalValue(*node.kids.front(), context)))
            {
                for (const QVariant &member : node.list)
                {
                    if (sameValue(candidate, member))
                    {
                        hit = true;
                        break;
                    }
                }
                if (hit)
                    break;
            }
            return node.op == Op::In ? hit : !hit;
        }

        case Op::Regex:
        case Op::NotRegex: {
            const bool matched = node.regex && node.regex->isValid() &&
                                 node.regex->match(evalValue(*node.kids.front(), context).toString()).hasMatch();
            return node.op == Op::Regex ? matched : !matched;
        }
    }
    return false;
}

} // namespace

ContextKeyExpr ContextKeyExpr::compile(const QString &source, QString *error)
{
    ContextKeyExpr expression;
    expression.m_source = source;
    if (source.trimmed().isEmpty())
    {
        expression.empty_ = true;
        expression.valid_ = true;
        return expression;
    }

    expression.empty_ = false;
    Parser parser(source);
    NodePtr root = parser.parse();
    if (!root || !parser.error().isEmpty())
    {
        expression.valid_ = false;
        // 解析失败折成恒假：不抛异常，调用方把 error 送进诊断。
        auto node = std::make_shared<Node>();
        node->op = Op::Literal;
        node->literal = false;
        expression.m_root = node;
        if (error)
            *error = parser.error().isEmpty() ? QStringLiteral("when 解析失败") : parser.error();
        return expression;
    }
    expression.valid_ = true;
    expression.m_root = root;
    return expression;
}

bool ContextKeyExpr::evaluate(const IContextKeyService &context) const
{
    if (empty_)
        return true;
    if (!m_root)
        return false;
    return evalNode(*m_root, context);
}

} // namespace nextpilot::plotscope::commands

// ============================================================================
// 基准 contextkey.ts 类型体系的 C++ 一比一实现（逐方法忠实翻译，非空壳）。
// 与上面 commands 层的 evalNode 求值并存但语义同源：本层让每个具名 Expr 自带完整求值。
// ============================================================================
namespace nextpilot::plotscope::contextkey {

// 对位基准 contextkey.ts:16 CONSTANT_VALUES（平台常量折叠）。
namespace {
const QHash<QString, bool> &constantValues()
{
    static const QHash<QString, bool> table = {
        {QStringLiteral("false"), false},      {QStringLiteral("true"), true},
#if defined(Q_OS_MACOS)
        {QStringLiteral("isMac"), true},       {QStringLiteral("isMacNative"), true},
        {QStringLiteral("isLinux"), false},    {QStringLiteral("isWindows"), false},
#elif defined(Q_OS_LINUX)
        {QStringLiteral("isMac"), false},      {QStringLiteral("isMacNative"), false},
        {QStringLiteral("isLinux"), true},     {QStringLiteral("isWindows"), false},
#else
        {QStringLiteral("isMac"), false},      {QStringLiteral("isMacNative"), false},
        {QStringLiteral("isLinux"), false},    {QStringLiteral("isWindows"), true},
#endif
        {QStringLiteral("isChromeOS"), false}, {QStringLiteral("isWeb"), false},
    };
    return table;
}
} // namespace

int cmp1(const QString &key1, const QString &key2) { return QString::compare(key1, key2); }

int cmp2(const QString &key1, const QVariant &value1, const QString &key2, const QVariant &value2)
{
    const int kc = QString::compare(key1, key2);
    if (kc != 0)
        return kc;
    return QString::compare(value1.toString(), value2.toString());
}

int cmpExpr(const ContextKeyExpression &a, const ContextKeyExpression &b)
{
    if (!a || !b)
        return (a == b) ? 0 : (a ? 1 : -1);
    return a->cmp(b.get());
}

double parseFloat(const QVariant &value, bool *ok)
{
    if (value.typeId() == QMetaType::QString)
        return value.toString().toDouble(ok);
    if (ok)
        *ok = value.canConvert<double>();
    return value.toDouble();
}

// 对位基准 withFloatOrStr：字符串能 parseFloat 则转 double，结果须为 number/string 才可比较。
bool toComparableNumberOrString(const QVariant &in, QVariant *out)
{
    QVariant v = in;
    if (v.typeId() == QMetaType::QString)
    {
        bool parsed = false;
        const double n = v.toString().toDouble(&parsed);
        if (parsed)
        {
            *out = QVariant(n);
            return true;
        }
    }
    if (v.typeId() == QMetaType::QString || v.typeId() == QMetaType::Double || v.typeId() == QMetaType::Int ||
        v.typeId() == QMetaType::LongLong)
    {
        *out = v;
        return true;
    }
    return false;
}

// JS == 松散相等（对位基准 EqualsExpr 的 `==`）。
bool looseEqual(const QVariant &lhs, const QVariant &rhs)
{
    if (!lhs.isValid() || !rhs.isValid())
        return !lhs.isValid() && !rhs.isValid();
    if (lhs.typeId() == QMetaType::Bool || rhs.typeId() == QMetaType::Bool)
        return lhs.toBool() == rhs.toBool();
    return QString::compare(lhs.toString(), rhs.toString(), Qt::CaseInsensitive) == 0;
}

bool truthy(const QVariant &value)
{
    if (!value.isValid())
        return false;
    if (value.typeId() == QMetaType::Bool)
        return value.toBool();
    if (value.typeId() == QMetaType::QString)
        return !value.toString().isEmpty();
    if (value.canConvert<double>())
        return value.toDouble() != 0.0;
    return false;
}

QList<QVariant> expandList(const QVariant &value)
{
    QList<QVariant> out;
    if (value.typeId() == QMetaType::QVariantList)
    {
        for (const QVariant &v : value.toList())
            out.push_back(v);
    }
    else if (value.isValid())
    {
        out.push_back(value);
    }
    return out;
}

// ---- ContextKeyFalseExpr / ContextKeyTrueExpr ----
ContextKeyExpression ContextKeyFalseExpr::instance()
{
    static const ContextKeyExpression e = std::make_shared<ContextKeyFalseExpr>();
    return e;
}
ContextKeyExpression ContextKeyFalseExpr::negate() const { return ContextKeyTrueExpr::instance(); }

ContextKeyExpression ContextKeyTrueExpr::instance()
{
    static const ContextKeyExpression e = std::make_shared<ContextKeyTrueExpr>();
    return e;
}
ContextKeyExpression ContextKeyTrueExpr::negate() const { return ContextKeyFalseExpr::instance(); }

// ---- ContextKeyDefinedExpr ----
// 对位基准 create：布尔常量折叠为 True/False，否则新建。
ContextKeyExpression ContextKeyDefinedExpr::create(const QString &key)
{
    const auto it = constantValues().constFind(key);
    if (it != constantValues().constEnd())
        return it.value() ? ContextKeyTrueExpr::instance() : ContextKeyFalseExpr::instance();
    return std::make_shared<ContextKeyDefinedExpr>(key);
}
int ContextKeyDefinedExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyDefinedExpr *>(other);
    return cmp1(m_key, o->m_key);
}
bool ContextKeyDefinedExpr::equals(const IContextKeyExpression *other) const
{
    return other->type() == type() && m_key == static_cast<const ContextKeyDefinedExpr *>(other)->m_key;
}
ContextKeyExpression ContextKeyDefinedExpr::substituteConstants() const
{
    const auto it = constantValues().constFind(m_key);
    if (it != constantValues().constEnd())
        return it.value() ? ContextKeyTrueExpr::instance() : ContextKeyFalseExpr::instance();
    return shared_from_this();
}
ContextKeyExpression ContextKeyDefinedExpr::negate() const { return ContextKeyNotExpr::create(m_key); }

// ---- ContextKeyEqualsExpr ----
ContextKeyExpression ContextKeyEqualsExpr::create(const QString &key, const QVariant &value)
{
    if (value.typeId() == QMetaType::Bool)
        return value.toBool() ? ContextKeyDefinedExpr::create(key) : ContextKeyNotExpr::create(key);
    const auto it = constantValues().constFind(key);
    if (it != constantValues().constEnd())
    {
        const QString trueValue = it.value() ? QStringLiteral("true") : QStringLiteral("false");
        return value.toString() == trueValue ? ContextKeyTrueExpr::instance() : ContextKeyFalseExpr::instance();
    }
    return std::make_shared<ContextKeyEqualsExpr>(key, value);
}
int ContextKeyEqualsExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyEqualsExpr *>(other);
    return cmp2(m_key, m_value, o->m_key, o->m_value);
}
bool ContextKeyEqualsExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyEqualsExpr *>(other);
    return m_key == o->m_key && looseEqual(m_value, o->m_value);
}
ContextKeyExpression ContextKeyEqualsExpr::substituteConstants() const
{
    const auto it = constantValues().constFind(m_key);
    if (it != constantValues().constEnd())
    {
        const QString trueValue = it.value() ? QStringLiteral("true") : QStringLiteral("false");
        return m_value.toString() == trueValue ? ContextKeyTrueExpr::instance() : ContextKeyFalseExpr::instance();
    }
    return shared_from_this();
}
ContextKeyExpression ContextKeyEqualsExpr::negate() const { return ContextKeyNotEqualsExpr::create(m_key, m_value); }

// ---- ContextKeyNotEqualsExpr ----
ContextKeyExpression ContextKeyNotEqualsExpr::create(const QString &key, const QVariant &value)
{
    if (value.typeId() == QMetaType::Bool)
        return value.toBool() ? ContextKeyNotExpr::create(key) : ContextKeyDefinedExpr::create(key);
    const auto it = constantValues().constFind(key);
    if (it != constantValues().constEnd())
    {
        const QString falseValue = it.value() ? QStringLiteral("true") : QStringLiteral("false");
        return value.toString() == falseValue ? ContextKeyFalseExpr::instance() : ContextKeyTrueExpr::instance();
    }
    return std::make_shared<ContextKeyNotEqualsExpr>(key, value);
}
int ContextKeyNotEqualsExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyNotEqualsExpr *>(other);
    return cmp2(m_key, m_value, o->m_key, o->m_value);
}
bool ContextKeyNotEqualsExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyNotEqualsExpr *>(other);
    return m_key == o->m_key && looseEqual(m_value, o->m_value);
}
ContextKeyExpression ContextKeyNotEqualsExpr::substituteConstants() const
{
    const auto it = constantValues().constFind(m_key);
    if (it != constantValues().constEnd())
    {
        const QString falseValue = it.value() ? QStringLiteral("true") : QStringLiteral("false");
        return m_value.toString() == falseValue ? ContextKeyFalseExpr::instance() : ContextKeyTrueExpr::instance();
    }
    return shared_from_this();
}
ContextKeyExpression ContextKeyNotEqualsExpr::negate() const { return ContextKeyEqualsExpr::create(m_key, m_value); }

// ---- ContextKeyNotExpr ----
ContextKeyExpression ContextKeyNotExpr::create(const QString &key)
{
    const auto it = constantValues().constFind(key);
    if (it != constantValues().constEnd())
        return it.value() ? ContextKeyFalseExpr::instance() : ContextKeyTrueExpr::instance();
    return std::make_shared<ContextKeyNotExpr>(key);
}
int ContextKeyNotExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    return cmp1(m_key, static_cast<const ContextKeyNotExpr *>(other)->m_key);
}
bool ContextKeyNotExpr::equals(const IContextKeyExpression *other) const
{
    return other->type() == type() && m_key == static_cast<const ContextKeyNotExpr *>(other)->m_key;
}
ContextKeyExpression ContextKeyNotExpr::substituteConstants() const
{
    const auto it = constantValues().constFind(m_key);
    if (it != constantValues().constEnd())
        return it.value() ? ContextKeyFalseExpr::instance() : ContextKeyTrueExpr::instance();
    return shared_from_this();
}
ContextKeyExpression ContextKeyNotExpr::negate() const { return ContextKeyDefinedExpr::create(m_key); }

// ---- ContextKeyInExpr / ContextKeyNotInExpr ----
ContextKeyExpression ContextKeyInExpr::create(const QString &key, const QString &valueKey)
{
    return std::make_shared<ContextKeyInExpr>(key, valueKey);
}
bool ContextKeyInExpr::evaluate(const IContext &context) const
{
    // 对位基准：source 为数组则 includes(item)；item 为串且 source 为对象则 hasOwnProperty。
    // C++ 以 QVariantList 承载数组、QVariantMap 承载对象。
    const QVariant source = context.getValue(m_valueKey);
    const QVariant item = context.getValue(m_key);
    if (source.typeId() == QMetaType::QVariantList)
    {
        for (const QVariant &v : source.toList())
            if (looseEqual(v, item))
                return true;
        return false;
    }
    if (item.typeId() == QMetaType::QString && source.typeId() == QMetaType::QVariantMap)
        return source.toMap().contains(item.toString());
    return false;
}
int ContextKeyInExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyInExpr *>(other);
    return cmp2(m_key, m_valueKey, o->m_key, o->m_valueKey);
}
bool ContextKeyInExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyInExpr *>(other);
    return m_key == o->m_key && m_valueKey == o->m_valueKey;
}
ContextKeyExpression ContextKeyInExpr::negate() const { return ContextKeyNotInExpr::create(m_key, m_valueKey); }

ContextKeyExpression ContextKeyNotInExpr::create(const QString &key, const QString &valueKey)
{
    return std::make_shared<ContextKeyNotInExpr>(key, valueKey);
}
bool ContextKeyNotInExpr::evaluate(const IContext &context) const
{
    ContextKeyInExpr in(m_key, m_valueKey);
    return !in.evaluate(context);
}
int ContextKeyNotInExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    // 对位基准：委托 _negated.cmp(other._negated)。
    ContextKeyInExpr a(m_key, m_valueKey);
    const auto *o = static_cast<const ContextKeyNotInExpr *>(other);
    ContextKeyInExpr b(o->m_key, o->m_valueKey);
    return a.cmp(&b);
}
bool ContextKeyNotInExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyNotInExpr *>(other);
    return m_key == o->m_key && m_valueKey == o->m_valueKey;
}
ContextKeyExpression ContextKeyNotInExpr::negate() const { return ContextKeyInExpr::create(m_key, m_valueKey); }

// ---- 比较四族（Greater/GreaterEquals/Smaller/SmallerEquals）----
int ContextKeyCompareExprBase::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyCompareExprBase *>(other);
    return cmp2(m_key, m_value, o->m_key, o->m_value);
}
bool ContextKeyCompareExprBase::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyCompareExprBase *>(other);
    return m_key == o->m_key && looseEqual(m_value, o->m_value);
}

// 对位基准 withFloatOrStr：value 转成可比较的 number/string，否则返回 FalseExpr。
template <typename Make> static ContextKeyExpression withFloatOrStr(const QVariant &in, Make make)
{
    QVariant v;
    if (!toComparableNumberOrString(in, &v))
        return ContextKeyFalseExpr::instance();
    return make(v);
}

ContextKeyExpression ContextKeyGreaterExpr::create(const QString &key, const QVariant &value)
{
    return withFloatOrStr(value, [&](const QVariant &v) -> ContextKeyExpression {
        return std::make_shared<ContextKeyGreaterExpr>(key, v);
    });
}
bool ContextKeyGreaterExpr::evaluate(const IContext &context) const
{
    // 对位基准：value 为 string 时恒假；否则 parseFloat(context[key]) > value。
    if (m_value.typeId() == QMetaType::QString)
        return false;
    bool ok = false;
    const double a = parseFloat(context.getValue(m_key), &ok);
    return ok && a > m_value.toDouble();
}
ContextKeyExpression ContextKeyGreaterExpr::negate() const
{
    return ContextKeySmallerEqualsExpr::create(m_key, m_value);
}

ContextKeyExpression ContextKeyGreaterEqualsExpr::create(const QString &key, const QVariant &value)
{
    return withFloatOrStr(value, [&](const QVariant &v) -> ContextKeyExpression {
        return std::make_shared<ContextKeyGreaterEqualsExpr>(key, v);
    });
}
bool ContextKeyGreaterEqualsExpr::evaluate(const IContext &context) const
{
    if (m_value.typeId() == QMetaType::QString)
        return false;
    bool ok = false;
    const double a = parseFloat(context.getValue(m_key), &ok);
    return ok && a >= m_value.toDouble();
}
ContextKeyExpression ContextKeyGreaterEqualsExpr::negate() const
{
    return ContextKeySmallerExpr::create(m_key, m_value);
}

ContextKeyExpression ContextKeySmallerExpr::create(const QString &key, const QVariant &value)
{
    return withFloatOrStr(value, [&](const QVariant &v) -> ContextKeyExpression {
        return std::make_shared<ContextKeySmallerExpr>(key, v);
    });
}
bool ContextKeySmallerExpr::evaluate(const IContext &context) const
{
    if (m_value.typeId() == QMetaType::QString)
        return false;
    bool ok = false;
    const double a = parseFloat(context.getValue(m_key), &ok);
    return ok && a < m_value.toDouble();
}
ContextKeyExpression ContextKeySmallerExpr::negate() const
{
    return ContextKeyGreaterEqualsExpr::create(m_key, m_value);
}

ContextKeyExpression ContextKeySmallerEqualsExpr::create(const QString &key, const QVariant &value)
{
    return withFloatOrStr(value, [&](const QVariant &v) -> ContextKeyExpression {
        return std::make_shared<ContextKeySmallerEqualsExpr>(key, v);
    });
}
bool ContextKeySmallerEqualsExpr::evaluate(const IContext &context) const
{
    if (m_value.typeId() == QMetaType::QString)
        return false;
    bool ok = false;
    const double a = parseFloat(context.getValue(m_key), &ok);
    return ok && a <= m_value.toDouble();
}
ContextKeyExpression ContextKeySmallerEqualsExpr::negate() const
{
    return ContextKeyGreaterExpr::create(m_key, m_value);
}

// ---- ContextKeyRegexExpr / ContextKeyNotRegexExpr ----
ContextKeyExpression ContextKeyRegexExpr::create(const QString &key, const QRegularExpression &regexp)
{
    return std::make_shared<ContextKeyRegexExpr>(key, regexp);
}
int ContextKeyRegexExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyRegexExpr *>(other);
    const int kc = QString::compare(m_key, o->m_key);
    if (kc != 0)
        return kc;
    return QString::compare(m_regexp.pattern(), o->m_regexp.pattern());
}
bool ContextKeyRegexExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyRegexExpr *>(other);
    return m_key == o->m_key && m_regexp.pattern() == o->m_regexp.pattern();
}
bool ContextKeyRegexExpr::evaluate(const IContext &context) const
{
    return m_regexp.isValid() ? m_regexp.match(context.getValue(m_key).toString()).hasMatch() : false;
}
QString ContextKeyRegexExpr::serialize() const
{
    // 对位基准 `/${source}/${flags}`；C++ QRegularExpression 的 flags 以 pattern 内联表达，
    // 源串即完整模式，flags 无独立字符串承载，故直接输出 `/pattern/`。
    if (!m_regexp.isValid())
        return m_key + QStringLiteral(" =~ /invalid/");
    return m_key + QStringLiteral(" =~ /") + m_regexp.pattern() + QLatin1Char('/');
}
ContextKeyExpression ContextKeyRegexExpr::negate() const { return ContextKeyNotRegexExpr::create(*this); }

ContextKeyExpression ContextKeyNotRegexExpr::create(const ContextKeyRegexExpr &actual)
{
    const ContextKeyExpression a = ContextKeyRegexExpr::create(actual.key(), actual.regexp());
    return std::make_shared<ContextKeyNotRegexExpr>(a);
}
ContextKeyNotRegexExpr::ContextKeyNotRegexExpr(const ContextKeyExpression &actual)
    : ContextKeyExprBase(ContextKeyExprType::NotRegex, actual ? actual->keys() : QStringList{}), m_actual(actual)
{
}
int ContextKeyNotRegexExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    return cmpExpr(m_actual, static_cast<const ContextKeyNotRegexExpr *>(other)->m_actual);
}
bool ContextKeyNotRegexExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto &a = m_actual;
    const auto &b = static_cast<const ContextKeyNotRegexExpr *>(other)->m_actual;
    return a && b && a->equals(b.get());
}
bool ContextKeyNotRegexExpr::evaluate(const IContext &context) const
{
    return m_actual ? !m_actual->evaluate(context) : true;
}
QString ContextKeyNotRegexExpr::serialize() const
{
    const QString a = m_actual ? m_actual->serialize() : QString();
    return QStringLiteral("!(") + a + QLatin1Char(')');
}
ContextKeyExpression ContextKeyNotRegexExpr::map(IContextKeyExprMapper &mapFnc) const
{
    const ContextKeyExpression mapped = m_actual ? m_actual->map(mapFnc) : nullptr;
    return std::make_shared<ContextKeyNotRegexExpr>(mapped);
}
ContextKeyExpression ContextKeyNotRegexExpr::negate() const { return m_actual; }

// ---- normalize 辅助（对位基准 eliminateConstantsInArray / cmp 排序去重）----
namespace {
QList<ContextKeyExpression> eliminateConstantsInArray(const QList<ContextKeyExpression> &arr)
{
    QList<ContextKeyExpression> result;
    bool changed = false;
    for (const auto &e : arr)
    {
        ContextKeyExpression n = e ? e->substituteConstants() : e;
        if (n != e)
            changed = true;
        result.push_back(n);
    }
    return changed ? result : arr;
}

void sortAndDedup(QList<ContextKeyExpression> &expr)
{
    std::sort(expr.begin(), expr.end(),
              [](const ContextKeyExpression &a, const ContextKeyExpression &b) { return cmpExpr(a, b) < 0; });
    for (int i = 1; i < expr.size();)
    {
        if (expr[i - 1] && expr[i] && expr[i - 1]->equals(expr[i].get()))
            expr.removeAt(i);
        else
            ++i;
    }
}
} // namespace

// ---- ContextKeyAndExpr ----
ContextKeyExpression ContextKeyAndExpr::create(const QList<ContextKeyExpression> &exprs, bool extraRedundantCheck)
{
    QList<ContextKeyExpression> flat;
    bool hasTrue = false;
    for (const auto &e : exprs)
    {
        if (!e)
            continue;
        if (e->type() == ContextKeyExprType::True)
        {
            hasTrue = true;
            continue;
        }
        if (e->type() == ContextKeyExprType::False)
            return ContextKeyFalseExpr::instance();
        if (e->type() == ContextKeyExprType::And)
        {
            const auto *a = static_cast<const ContextKeyAndExpr *>(e.get());
            for (const auto &sub : a->m_exprs)
                flat.push_back(sub);
            continue;
        }
        flat.push_back(e);
    }
    if (flat.isEmpty())
        return hasTrue ? ContextKeyTrueExpr::instance() : ContextKeyExpression{};
    sortAndDedup(flat);
    if (flat.size() == 1)
        return flat.first();

    // 对位基准：分配 OR（不支持括号，把 AND 中的 OR 提升到顶层）。
    while (true)
    {
        int orIndex = -1;
        for (int i = flat.size() - 1; i >= 0; --i)
            if (flat[i] && flat[i]->type() == ContextKeyExprType::Or)
            {
                orIndex = i;
                break;
            }
        if (orIndex == -1)
            break;
        auto orExpr = std::static_pointer_cast<const ContextKeyOrExpr>(flat.takeAt(orIndex));
        ContextKeyExpression second = flat.isEmpty() ? ContextKeyExpression{} : flat.takeLast();
        QList<ContextKeyExpression> distributed;
        for (const auto &el : orExpr->exprs())
        {
            QList<ContextKeyExpression> pair;
            pair.push_back(el);
            if (second)
                pair.push_back(second);
            distributed.push_back(ContextKeyAndExpr::create(pair, extraRedundantCheck));
        }
        ContextKeyExpression result = ContextKeyOrExpr::create(distributed, extraRedundantCheck);
        if (!result)
            break;
        if (result->type() == ContextKeyExprType::False)
            return ContextKeyFalseExpr::instance();
        flat.push_back(result);
        sortAndDedup(flat);
    }
    if (flat.size() == 1)
        return flat.first();

    // 对位基准：嵌套 AND 展平。
    QList<ContextKeyExpression> normalized;
    for (const auto &e : flat)
    {
        if (e && e->type() == ContextKeyExprType::And)
        {
            const auto *a = static_cast<const ContextKeyAndExpr *>(e.get());
            for (const auto &sub : a->m_exprs)
                if (normalized.isEmpty() || !normalized.last()->equals(sub.get()))
                    normalized.push_back(sub);
        }
        else if (normalized.isEmpty() || !e || !normalized.last()->equals(e.get()))
        {
            normalized.push_back(e);
        }
    }
    flat = normalized;

    // 对位基准：A && !A 冗余消解。
    if (extraRedundantCheck)
    {
        for (int i = 0; i < flat.size(); ++i)
            for (int j = i + 1; j < flat.size(); ++j)
                if (flat[i] && flat[j])
                {
                    ContextKeyExpression ni = flat[i]->negate();
                    if (ni && ni->equals(flat[j].get()))
                        return ContextKeyFalseExpr::instance();
                }
        if (flat.size() == 1)
            return flat.first();
    }
    return std::make_shared<ContextKeyAndExpr>(flat);
}
int ContextKeyAndExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyAndExpr *>(other);
    if (m_exprs.size() != o->m_exprs.size())
        return m_exprs.size() < o->m_exprs.size() ? -1 : 1;
    for (int i = 0; i < m_exprs.size(); ++i)
    {
        const int r = cmpExpr(m_exprs[i], o->m_exprs[i]);
        if (r != 0)
            return r;
    }
    return 0;
}
bool ContextKeyAndExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyAndExpr *>(other);
    if (m_exprs.size() != o->m_exprs.size())
        return false;
    for (int i = 0; i < m_exprs.size(); ++i)
        if (!m_exprs[i] || !o->m_exprs[i] || !m_exprs[i]->equals(o->m_exprs[i].get()))
            return false;
    return true;
}
QString ContextKeyAndExpr::serialize() const
{
    QStringList parts;
    for (const auto &e : m_exprs)
        if (e)
            parts << e->serialize();
    return parts.join(QStringLiteral(" && "));
}
QStringList ContextKeyAndExpr::keys() const
{
    QStringList result;
    for (const auto &e : m_exprs)
        if (e)
            result << e->keys();
    return result;
}
ContextKeyExpression ContextKeyAndExpr::substituteConstants() const
{
    const QList<ContextKeyExpression> arr = eliminateConstantsInArray(m_exprs);
    if (arr.size() == m_exprs.size())
    {
        bool same = true;
        for (int i = 0; i < arr.size(); ++i)
            if (arr[i] != m_exprs[i])
            {
                same = false;
                break;
            }
        if (same)
            return shared_from_this();
    }
    return ContextKeyAndExpr::create(arr, false);
}
ContextKeyExpression ContextKeyAndExpr::map(IContextKeyExprMapper &mapFnc) const
{
    QList<ContextKeyExpression> mapped;
    for (const auto &e : m_exprs)
        mapped.push_back(e ? e->map(mapFnc) : e);
    return std::make_shared<ContextKeyAndExpr>(mapped);
}
ContextKeyExpression ContextKeyAndExpr::negate() const
{
    QList<ContextKeyExpression> result;
    for (const auto &e : m_exprs)
        result.push_back(e ? e->negate() : nullptr);
    return ContextKeyOrExpr::create(result, true);
}

// ---- ContextKeyOrExpr ----
ContextKeyExpression ContextKeyOrExpr::create(const QList<ContextKeyExpression> &exprs, bool extraRedundantCheck)
{
    QList<ContextKeyExpression> flat;
    bool hasFalse = false;
    for (const auto &e : exprs)
    {
        if (!e)
            continue;
        if (e->type() == ContextKeyExprType::False)
        {
            hasFalse = true;
            continue;
        }
        if (e->type() == ContextKeyExprType::True)
            return ContextKeyTrueExpr::instance();
        if (e->type() == ContextKeyExprType::Or)
        {
            const auto *o = static_cast<const ContextKeyOrExpr *>(e.get());
            for (const auto &sub : o->m_exprs)
                flat.push_back(sub);
            continue;
        }
        flat.push_back(e);
    }
    if (flat.isEmpty())
        return hasFalse ? ContextKeyFalseExpr::instance() : ContextKeyExpression{};
    sortAndDedup(flat);
    if (flat.size() == 1)
        return flat.first();

    if (extraRedundantCheck)
    {
        for (int i = 0; i < flat.size(); ++i)
            for (int j = i + 1; j < flat.size(); ++j)
                if (flat[i] && flat[j])
                {
                    ContextKeyExpression ni = flat[i]->negate();
                    if (ni && ni->equals(flat[j].get()))
                        return ContextKeyTrueExpr::instance();
                }
        if (flat.size() == 1)
            return flat.first();
    }
    return std::make_shared<ContextKeyOrExpr>(flat);
}
int ContextKeyOrExpr::cmp(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return static_cast<int>(type()) - static_cast<int>(other->type());
    const auto *o = static_cast<const ContextKeyOrExpr *>(other);
    if (m_exprs.size() != o->m_exprs.size())
        return m_exprs.size() < o->m_exprs.size() ? -1 : 1;
    for (int i = 0; i < m_exprs.size(); ++i)
    {
        const int r = cmpExpr(m_exprs[i], o->m_exprs[i]);
        if (r != 0)
            return r;
    }
    return 0;
}
bool ContextKeyOrExpr::equals(const IContextKeyExpression *other) const
{
    if (other->type() != type())
        return false;
    const auto *o = static_cast<const ContextKeyOrExpr *>(other);
    if (m_exprs.size() != o->m_exprs.size())
        return false;
    for (int i = 0; i < m_exprs.size(); ++i)
        if (!m_exprs[i] || !o->m_exprs[i] || !m_exprs[i]->equals(o->m_exprs[i].get()))
            return false;
    return true;
}
QString ContextKeyOrExpr::serialize() const
{
    QStringList parts;
    for (const auto &e : m_exprs)
        if (e)
            parts << e->serialize();
    return parts.join(QStringLiteral(" || "));
}
QStringList ContextKeyOrExpr::keys() const
{
    QStringList result;
    for (const auto &e : m_exprs)
        if (e)
            result << e->keys();
    return result;
}
ContextKeyExpression ContextKeyOrExpr::substituteConstants() const
{
    const QList<ContextKeyExpression> arr = eliminateConstantsInArray(m_exprs);
    if (arr.size() == m_exprs.size())
    {
        bool same = true;
        for (int i = 0; i < arr.size(); ++i)
            if (arr[i] != m_exprs[i])
            {
                same = false;
                break;
            }
        if (same)
            return shared_from_this();
    }
    return ContextKeyOrExpr::create(arr, false);
}
ContextKeyExpression ContextKeyOrExpr::map(IContextKeyExprMapper &mapFnc) const
{
    QList<ContextKeyExpression> mapped;
    for (const auto &e : m_exprs)
        mapped.push_back(e ? e->map(mapFnc) : e);
    return std::make_shared<ContextKeyOrExpr>(mapped);
}
ContextKeyExpression ContextKeyOrExpr::negate() const
{
    QList<ContextKeyExpression> result;
    for (const auto &e : m_exprs)
        result.push_back(e ? e->negate() : nullptr);
    return ContextKeyAndExpr::create(result, true);
}

// 对位基准 contextkey.ts:2175 allElementsIncluded。
// 基准用 cmp 游标推进：p 的元素在 q 里缺席即返回 false；相等则两个游标同进，否则 q 游标进。
bool allElementsIncluded(const QList<ContextKeyExpression> &p, const QList<ContextKeyExpression> &q)
{
    int pIndex = 0;
    int qIndex = 0;
    while (pIndex < p.size() && qIndex < q.size())
    {
        const int cmp = p.at(pIndex)->cmp(q.at(qIndex).get());

        if (cmp < 0)
        {
            // p 的元素在 q 里缺席
            return false;
        }
        if (cmp == 0)
        {
            ++pIndex;
            ++qIndex;
        }
        else
        {
            ++qIndex;
        }
    }
    return pIndex == p.size();
}

// 对位基准 contextkey.ts:2130 implies。
bool implies(const ContextKeyExpression &p, const ContextKeyExpression &q)
{
    if (!p || !q)
    {
        return false;
    }

    if (p->type() == ContextKeyExprType::False || q->type() == ContextKeyExprType::True)
    {
        // false 蕴含任何表达式；任何表达式蕴含 true
        return true;
    }

    if (p->type() == ContextKeyExprType::Or)
    {
        if (q->type() == ContextKeyExprType::Or)
        {
            // `a || b || c` 只能蕴含形如 `a || b || c || d`
            return allElementsIncluded(static_cast<const ContextKeyOrExpr *>(p.get())->exprs(),
                                       static_cast<const ContextKeyOrExpr *>(q.get())->exprs());
        }
        return false;
    }

    if (q->type() == ContextKeyExprType::Or)
    {
        for (const ContextKeyExpression &element : static_cast<const ContextKeyOrExpr *>(q.get())->exprs())
        {
            if (implies(p, element))
            {
                return true;
            }
        }
        return false;
    }

    if (p->type() == ContextKeyExprType::And)
    {
        if (q->type() == ContextKeyExprType::And)
        {
            // `a && b && c` 蕴含 `a && c`
            return allElementsIncluded(static_cast<const ContextKeyAndExpr *>(q.get())->exprs(),
                                       static_cast<const ContextKeyAndExpr *>(p.get())->exprs());
        }
        for (const ContextKeyExpression &element : static_cast<const ContextKeyAndExpr *>(p.get())->exprs())
        {
            if (implies(element, q))
            {
                return true;
            }
        }
        return false;
    }

    return p->equals(q.get());
}

} // namespace nextpilot::plotscope::contextkey
