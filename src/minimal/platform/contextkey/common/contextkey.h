#pragma once

// when 表达式：语法与语义抄 VS Code 的 contextkey（子集），不引入函数/算术/赋值。
//
// 语法白名单（按优先级从紧到松）：
//   !           一元非，绑定最紧
//   == != < <= > >=         比较（两侧同为数值则按数值比，否则按字符串比）
//   in / not in             左侧是右侧集合的成员（左侧为列表时任一元素命中即真）
//   =~ / not =~             正则（QRegularExpression，非法正则视为不匹配）
//   &&          逻辑与
//   ||          逻辑或
//   ( )         布尔分组；在 in 的右侧 ( "a", "b" ) 是值集合
//   "xxx"       带引号字符串；true / false；整数与小数
//   裸标识符     当作上下文键，按真值求值（bool true / 非零数 / 非空串 为真）
//
// 语义约定：
//   - 未定义的键求值为假（与 VS Code 一致），不报错。
//   - 字符串比较忽略大小写；数值比较在两侧都能转成数字时启用。
//   - 解析失败不抛异常：得到一个恒假表达式 + error 文本，调用方负责进诊断。
//
// 性能约定：compile 只在装载期做一次（缓存由 CommandsRegistry 持有），
// 运行期 evaluate 只走已经建好的节点树，不再解析字符串。

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::commands {

struct ContextKeyNode;

// 上下文键的三层作用域（对位 VSCode ContextKeyService 的 scoped 树，本仓简化为固定三层）。
// 归 common 层，browser 的 ContextKeyService 与 when 表达式共用，避免 common→browser 反向 include。
enum class ContextKeyScope
{
    Global = 0,
    Panel = 1,
    View = 2,
};

// 对位基准 contextkey.ts 的 IContext / IContextKeyService：上下文键服务的最小读/写契约。
// 放在 common 层是为了让 RawContextKey<T> 与 ContextKeyExpr::evaluate 依赖一个完整类型，
// 而不是具体 ContextKeyService（其定义在 browser 层，common 头文件里只有前向声明）。
// 这样 clang/MSVC 不再因 "member access into incomplete type" 拒绝模板实例化，同时不产生
// common→browser 反向 include（层契约）。browser 的 ContextKeyService 继承并实现此接口。
class IContextKeyService
{
public:
    virtual ~IContextKeyService() = default;

    virtual QVariant getValue(const QString &key) const = 0;
    virtual void set(ContextKeyScope scope, const QString &key, const QVariant &value) = 0;
    virtual void reset(ContextKeyScope scope, const QString &key) = 0;

    // 对位基准 `contextMatchesRules(rules)`：when 源串 → 表达式（服务内缓存编译）→ 按当前上下文求值。
    // 编译缓存归服务，调用方（菜单可见性、命令键绑定）只交 when 源串，不接触缓存实现。
    // 空串恒真（基准空 when 不设限）。
    virtual bool contextMatchesRules(const QString &whenSource, QString *error = nullptr) const = 0;
};

class ContextKeyExpr
{
public:
    ContextKeyExpr() = default; // 空表达式 = 恒真

    // 解析失败时返回恒假表达式，并把原因写进 error（可为空）。
    static ContextKeyExpr compile(const QString &source, QString *error = nullptr);

    bool evaluate(const IContextKeyService &context) const;

    bool isTrue() const { return empty_; }
    bool isEmpty() const { return empty_; }
    bool isValid() const { return valid_; }
    QString source() const { return m_source; }

private:
    std::shared_ptr<const ContextKeyNode> m_root;
    QString m_source;
    bool empty_ = true; // 源串为空：恒真
    bool valid_ = true; // 解析成功
};

// RawContextKey<T>（对位 contextkey.ts 的 RawContextKey<T>，与 ContextKeyExpr 同文件）
// clang-format off
template <typename T>
class RawContextKey
// clang-format on
{
public:
    RawContextKey(QString key, T defaultValue) : m_key(std::move(key)), m_defaultValue(std::move(defaultValue)) {}

    const QString &key() const { return m_key; }

    // 未写入时返回默认值（VSCode 的 `get()` 同样带默认值语义）。
    T getValue(const IContextKeyService &service) const
    {
        const QVariant value = service.getValue(m_key);
        return value.isValid() ? value.value<T>() : m_defaultValue;
    }

    void setValue(IContextKeyService &service, const T &value) const
    {
        service.set(ContextKeyScope::Global, m_key, QVariant::fromValue(value));
    }

    void setValue(IContextKeyService &service, ContextKeyScope scope, const T &value) const
    {
        service.set(scope, m_key, QVariant::fromValue(value));
    }

    // 清除本键（回到默认值）。
    void reset(IContextKeyService &service, ContextKeyScope scope = ContextKeyScope::Global) const
    {
        service.reset(scope, m_key);
    }

private:
    QString m_key;
    T m_defaultValue;
};

} // namespace nextpilot::plotscope::commands

// ============================================================================
// 基准 contextkey.ts 类型体系的 C++ 一比一翻译（逐方法忠实实现，非空壳）。
// 上面 commands::ContextKeyExpr 是历史求值承载（43 处消费者，保持不动）；
// 本 namespace 按基准逐个补齐同名具名类型，每个 Expr 自带完整 evaluate/cmp/equals/
// serialize/keys/substituteConstants/map/negate，语义与基准一致，供后续按基准模块消费。
// C++ 承载差异：ContextKeyValue → QVariant；RegExp → QRegularExpression；
// ContextKeyExpression(联合) → std::shared_ptr<const IContextKeyExpression>；
// JS == → looseEqual，!! → truthy，parseFloat → parseFloat，均按基准语义实现。
// 跨类引用的方法（negate/substituteConstants/map 及 And/Or 归一化）声明于头文件、
// 定义在 contextkey.cpp（C++ 语言差异：类前向引用需完整类型）。
// ============================================================================
namespace nextpilot::plotscope::contextkey {

// IContextKeyExpression 前向声明（别名与 mapper 的返回类型需要）。
class IContextKeyExpression;

// 对位基准 contextkey.ts:39 ContextKeyExprType（16 值，数值与基准一致）。
enum class ContextKeyExprType
{
    False = 0,
    True = 1,
    Defined = 2,
    Not = 3,
    Equals = 4,
    NotEquals = 5,
    And = 6,
    Regex = 7,
    NotRegex = 8,
    Or = 9,
    In = 10,
    NotIn = 11,
    Greater = 12,
    GreaterEquals = 13,
    Smaller = 14,
    SmallerEquals = 15
};

// 前置声明（表达式联合体的成员）。
class ContextKeyFalseExpr;
class ContextKeyTrueExpr;
class ContextKeyDefinedExpr;
class ContextKeyNotExpr;
class ContextKeyEqualsExpr;
class ContextKeyNotEqualsExpr;
class ContextKeyRegexExpr;
class ContextKeyNotRegexExpr;
class ContextKeyAndExpr;
class ContextKeyOrExpr;
class ContextKeyInExpr;
class ContextKeyNotInExpr;
class ContextKeyGreaterExpr;
class ContextKeyGreaterEqualsExpr;
class ContextKeySmallerExpr;
class ContextKeySmallerEqualsExpr;

// 对位基准 contextkey.ts:2053 IContext。
class IContext
{
public:
    virtual ~IContext() = default;
    virtual QVariant getValue(const QString &key) const = 0;
};

// 对位基准 contextkey.ts:2049 ContextKeyValue = null | undefined | boolean | number | string。
// C++ 以 QVariant 承载该联合（invalid = null/undefined）。
using ContextKeyValue = QVariant;

// 对位基准 contextkey.ts:84 ContextKeyExpression（16 个 Expr 的联合）。
// C++ 以 shared_ptr<const IContextKeyExpression> 承载联合（多态持有任一 Expr）。
using ContextKeyExpression = std::shared_ptr<const IContextKeyExpression>;

// 对位基准 contextkey.ts:58 IContextKeyExprMapper（逐方法对齐，返回 ContextKeyExpression）。
class IContextKeyExprMapper
{
public:
    virtual ~IContextKeyExprMapper() = default;
    virtual ContextKeyExpression mapDefined(const QString &key) = 0;
    virtual ContextKeyExpression mapNot(const QString &key) = 0;
    virtual ContextKeyExpression mapEquals(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapNotEquals(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapGreater(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapGreaterEquals(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapSmaller(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapSmallerEquals(const QString &key, const QVariant &value) = 0;
    virtual ContextKeyExpression mapRegex(const QString &key, const QString &regexp) = 0;
    virtual ContextKeyExpression mapIn(const QString &key, const QString &valueKey) = 0;
    virtual ContextKeyExpression mapNotIn(const QString &key, const QString &valueKey) = 0;
};

// 对位基准 contextkey.ts:72 IContextKeyExpression（逐方法对齐）。
class IContextKeyExpression
{
public:
    virtual ~IContextKeyExpression() = default;
    virtual ContextKeyExprType type() const = 0;
    virtual int cmp(const IContextKeyExpression *other) const = 0;
    virtual bool equals(const IContextKeyExpression *other) const = 0;
    virtual ContextKeyExpression substituteConstants() const = 0;
    virtual bool evaluate(const IContext &context) const = 0;
    virtual QString serialize() const = 0;
    virtual QStringList keys() const = 0;
    virtual ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const = 0;
    virtual ContextKeyExpression negate() const = 0;
};

// 对位基准 contextkey.ts:130 ParserConfig。
struct ParserConfig
{
    bool regexParsingWithErrorRecovery = true;
};

// 对位基准 contextkey.ts:141 ParsingError。
struct ParsingError
{
    QString message;
    int offset = 0;
    QString lexeme;
    QString additionalInfo;
};

// 对位基准 contextkey.ts:1996 ContextKeyInfo。
struct ContextKeyInfo
{
    QString key;
    QString type;
    QString description;
};

// 对位基准 contextkey.ts:2057 IContextKey<T>。
// clang-format off
template <typename T = ContextKeyValue>
class IContextKey
// clang-format on
{
public:
    virtual ~IContextKey() = default;
    virtual void set(const T &value) = 0;
    virtual void reset() = 0;
    virtual bool get() const = 0;
};

// 对位基准 contextkey.ts:2063 IContextKeyServiceTarget。
class IContextKeyServiceTarget
{
public:
    virtual ~IContextKeyServiceTarget() = default;
};

// 对位基准 contextkey.ts:2073 IReadableSet<T>。
// clang-format off
template <typename T>
class IReadableSet
// clang-format on
{
public:
    virtual ~IReadableSet() = default;
    virtual bool has(const T &value) const = 0;
};

// 对位基准 contextkey.ts:2077 IContextKeyChangeEvent。
struct IContextKeyChangeEvent
{
    virtual ~IContextKeyChangeEvent() = default;
    virtual bool affectsSomeKeys(const QStringList &keys) const = 0;
};

// ---- 求值工具（对位基准 contextkey.ts 的 cmp/cmp1/cmp2 与 JS ==/truthy/parseFloat 语义）----
// 声明于此供具名 Expr 类内联求值；实现在 contextkey.cpp 的 contextkey 命名空间。
int cmp1(const QString &key1, const QString &key2);
int cmp2(const QString &key1, const QVariant &value1, const QString &key2, const QVariant &value2);
int cmpExpr(const ContextKeyExpression &a, const ContextKeyExpression &b);
bool looseEqual(const QVariant &lhs, const QVariant &rhs);
bool truthy(const QVariant &value);
bool toComparableNumberOrString(const QVariant &in, QVariant *out);
double parseFloat(const QVariant &value, bool *ok);
QList<QVariant> expandList(const QVariant &value);

// 表达式基类：公共字段与默认实现（对位基准各 Expr 的公共 cmp/equals/keys）。
// enable_shared_from_this 让 substituteConstants/map 无变化时返回自身共享指针。
// 语言差异可豁免：基准 16 个 Expr 各自 implements IContextKeyExpression、无公共基类，
// C++ 以辅助基类收敛公共字段/默认方法（具名层仍逐个对齐）；只换实现形式，功能与结果一致。
class ContextKeyExprBase : public IContextKeyExpression, public std::enable_shared_from_this<ContextKeyExprBase>
{
public:
    ContextKeyExprBase(ContextKeyExprType t, QStringList keys) : m_type(t), m_keys(std::move(keys)) {}
    ContextKeyExprType type() const override { return m_type; }
    int cmp(const IContextKeyExpression *other) const override
    {
        return static_cast<int>(m_type) - static_cast<int>(other->type());
    }
    bool equals(const IContextKeyExpression *other) const override { return other && other->type() == m_type; }
    QStringList keys() const override { return m_keys; }
    ContextKeyExpression substituteConstants() const override { return shared_from_this(); }
    ContextKeyExpression map(IContextKeyExprMapper &) const override { return shared_from_this(); }
    ContextKeyExpression negate() const override { return nullptr; }

protected:
    ContextKeyExprType m_type;
    QStringList m_keys;
};

// 对位基准 contextkey.ts:684 ContextKeyFalseExpr。
class ContextKeyFalseExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression instance();
    ContextKeyFalseExpr() : ContextKeyExprBase(ContextKeyExprType::False, {}) {}
    bool evaluate(const IContext &) const override { return false; }
    QString serialize() const override { return QStringLiteral("false"); }
    ContextKeyExpression negate() const override;
};

// 对位基准 contextkey.ts:725 ContextKeyTrueExpr。
class ContextKeyTrueExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression instance();
    ContextKeyTrueExpr() : ContextKeyExprBase(ContextKeyExprType::True, {}) {}
    bool evaluate(const IContext &) const override { return true; }
    QString serialize() const override { return QStringLiteral("true"); }
    ContextKeyExpression negate() const override;
};

// 对位基准 contextkey.ts:766 ContextKeyDefinedExpr。
class ContextKeyDefinedExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key);
    explicit ContextKeyDefinedExpr(const QString &key)
        : ContextKeyExprBase(ContextKeyExprType::Defined, {key}), m_key(key)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override { return truthy(context.getValue(m_key)); }
    QString serialize() const override { return m_key; }
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapDefined(m_key); }
    ContextKeyExpression negate() const override;

    const QString &key() const { return m_key; }

private:
    QString m_key;
};

// 对位基准 contextkey.ts:829 ContextKeyEqualsExpr。
class ContextKeyEqualsExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeyEqualsExpr(const QString &key, const QVariant &value)
        : ContextKeyExprBase(ContextKeyExprType::Equals, {key}), m_key(key), m_value(value)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    // 对位基准 `context.getValue(key) == value`（JS 松散相等）。
    bool evaluate(const IContext &context) const override { return looseEqual(context.getValue(m_key), m_value); }
    QString serialize() const override
    {
        return m_key + QStringLiteral(" == '") + m_value.toString() + QLatin1Char('\'');
    }
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapEquals(m_key, m_value); }
    ContextKeyExpression negate() const override;

    const QString &key() const { return m_key; }
    const QVariant &value() const { return m_value; }

private:
    QString m_key;
    QVariant m_value;
};

// 对位基准 contextkey.ts:1044 ContextKeyNotEqualsExpr。
class ContextKeyNotEqualsExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeyNotEqualsExpr(const QString &key, const QVariant &value)
        : ContextKeyExprBase(ContextKeyExprType::NotEquals, {key}), m_key(key), m_value(value)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    // 对位基准 `context.getValue(key) != value`（JS 松散不等）。
    bool evaluate(const IContext &context) const override { return !looseEqual(context.getValue(m_key), m_value); }
    QString serialize() const override
    {
        return m_key + QStringLiteral(" != '") + m_value.toString() + QLatin1Char('\'');
    }
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override
    {
        return mapFnc.mapNotEquals(m_key, m_value);
    }
    ContextKeyExpression negate() const override;

private:
    QString m_key;
    QVariant m_value;
};

// 对位基准 contextkey.ts:1119 ContextKeyNotExpr。
class ContextKeyNotExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key);
    explicit ContextKeyNotExpr(const QString &key) : ContextKeyExprBase(ContextKeyExprType::Not, {key}), m_key(key) {}
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    // 对位基准 `!context.getValue(key)`。
    bool evaluate(const IContext &context) const override { return !truthy(context.getValue(m_key)); }
    QString serialize() const override { return QLatin1Char('!') + m_key; }
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapNot(m_key); }
    ContextKeyExpression negate() const override;

    const QString &key() const { return m_key; }

private:
    QString m_key;
};

// 对位基准 contextkey.ts:901 ContextKeyInExpr。
class ContextKeyInExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QString &valueKey);
    ContextKeyInExpr(const QString &key, const QString &valueKey)
        : ContextKeyExprBase(ContextKeyExprType::In, {key, valueKey}), m_key(key), m_valueKey(valueKey)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override;
    QString serialize() const override { return m_key + QStringLiteral(" in '") + m_valueKey + QLatin1Char('\''); }
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapIn(m_key, m_valueKey); }
    ContextKeyExpression negate() const override;

    const QString &key() const { return m_key; }
    const QString &valueKey() const { return m_valueKey; }

private:
    QString m_key;
    QString m_valueKey;
};

// 对位基准 contextkey.ts:988 ContextKeyNotInExpr。
class ContextKeyNotInExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QString &valueKey);
    ContextKeyNotInExpr(const QString &key, const QString &valueKey)
        : ContextKeyExprBase(ContextKeyExprType::NotIn, {key, valueKey}), m_key(key), m_valueKey(valueKey)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override;
    QString serialize() const override { return m_key + QStringLiteral(" not in '") + m_valueKey + QLatin1Char('\''); }
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override
    {
        return mapFnc.mapNotIn(m_key, m_valueKey);
    }
    ContextKeyExpression negate() const override;

private:
    QString m_key;
    QString m_valueKey;
};

// 比较表达式公共基类（Greater/GreaterEquals/Smaller/SmallerEquals，对位基准 withFloatOrStr 后四族）。
// 语言差异可豁免：基准四个比较 Expr 无公共基类，C++ 以辅助基类收敛公共字段（具名层逐个对齐）；
// 只换实现形式，功能与结果一致。
class ContextKeyCompareExprBase : public ContextKeyExprBase
{
public:
    ContextKeyCompareExprBase(ContextKeyExprType t, const QString &key, const QVariant &value)
        : ContextKeyExprBase(t, {key}), m_key(key), m_value(value)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    QString serialize() const override
    {
        return m_key + QLatin1Char(' ') + op() + QLatin1Char(' ') + m_value.toString();
    }

protected:
    virtual QString op() const = 0;
    QString m_key;
    QVariant m_value;
};

// 对位基准 contextkey.ts:1196 ContextKeyGreaterExpr。
class ContextKeyGreaterExpr final : public ContextKeyCompareExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeyGreaterExpr(const QString &key, const QVariant &value)
        : ContextKeyCompareExprBase(ContextKeyExprType::Greater, key, value)
    {
    }
    bool evaluate(const IContext &context) const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapGreater(m_key, m_value); }
    ContextKeyExpression negate() const override;

protected:
    QString op() const override { return QStringLiteral(">"); }
};

// 对位基准 contextkey.ts:1255 ContextKeyGreaterEqualsExpr。
class ContextKeyGreaterEqualsExpr final : public ContextKeyCompareExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeyGreaterEqualsExpr(const QString &key, const QVariant &value)
        : ContextKeyCompareExprBase(ContextKeyExprType::GreaterEquals, key, value)
    {
    }
    bool evaluate(const IContext &context) const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override
    {
        return mapFnc.mapGreaterEquals(m_key, m_value);
    }
    ContextKeyExpression negate() const override;

protected:
    QString op() const override { return QStringLiteral(">="); }
};

// 对位基准 contextkey.ts:1314 ContextKeySmallerExpr。
class ContextKeySmallerExpr final : public ContextKeyCompareExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeySmallerExpr(const QString &key, const QVariant &value)
        : ContextKeyCompareExprBase(ContextKeyExprType::Smaller, key, value)
    {
    }
    bool evaluate(const IContext &context) const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override { return mapFnc.mapSmaller(m_key, m_value); }
    ContextKeyExpression negate() const override;

protected:
    QString op() const override { return QStringLiteral("<"); }
};

// 对位基准 contextkey.ts:1374 ContextKeySmallerEqualsExpr。
class ContextKeySmallerEqualsExpr final : public ContextKeyCompareExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QVariant &value);
    ContextKeySmallerEqualsExpr(const QString &key, const QVariant &value)
        : ContextKeyCompareExprBase(ContextKeyExprType::SmallerEquals, key, value)
    {
    }
    bool evaluate(const IContext &context) const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override
    {
        return mapFnc.mapSmallerEquals(m_key, m_value);
    }
    ContextKeyExpression negate() const override;

protected:
    QString op() const override { return QStringLiteral("<="); }
};

// 对位基准 contextkey.ts:1434 ContextKeyRegexExpr（regexp 以 QRegularExpression 承载）。
class ContextKeyRegexExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const QString &key, const QRegularExpression &regexp);
    ContextKeyRegexExpr(const QString &key, const QRegularExpression &regexp)
        : ContextKeyExprBase(ContextKeyExprType::Regex, {key}), m_key(key), m_regexp(regexp)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override;
    QString serialize() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override
    {
        return mapFnc.mapRegex(m_key, m_regexp.pattern());
    }
    ContextKeyExpression negate() const override;

    const QString &key() const { return m_key; }
    const QRegularExpression &regexp() const { return m_regexp; }

private:
    QString m_key;
    QRegularExpression m_regexp;
};

// 对位基准 contextkey.ts:1512 ContextKeyNotRegexExpr。
class ContextKeyNotRegexExpr final : public ContextKeyExprBase
{
public:
    static ContextKeyExpression create(const ContextKeyRegexExpr &actual);
    explicit ContextKeyNotRegexExpr(const ContextKeyExpression &actual);
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override;
    QString serialize() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override;
    ContextKeyExpression negate() const override;

    const ContextKeyExpression &actual() const { return m_actual; }

private:
    ContextKeyExpression m_actual; // 恒为 ContextKeyRegexExpr
};

// 对位基准 contextkey.ts:1595 ContextKeyAndExpr。
class ContextKeyAndExpr final : public ContextKeyExprBase
{
public:
    // 对位基准 ContextKeyAndExpr.create：归一化（去 True/False、展平、排序去重、消解冗余、分配 OR）。
    static ContextKeyExpression create(const QList<ContextKeyExpression> &exprs, bool extraRedundantCheck = true);
    explicit ContextKeyAndExpr(const QList<ContextKeyExpression> &exprs)
        : ContextKeyExprBase(ContextKeyExprType::And, {}), m_exprs(exprs)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override
    {
        for (const auto &e : m_exprs)
            if (e && !e->evaluate(context))
                return false;
        return true;
    }
    QString serialize() const override;
    QStringList keys() const override;
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override;
    ContextKeyExpression negate() const override;

    const QList<ContextKeyExpression> &exprs() const { return m_exprs; }

private:
    QList<ContextKeyExpression> m_exprs;
};

// 对位基准 contextkey.ts:1809 ContextKeyOrExpr。
class ContextKeyOrExpr final : public ContextKeyExprBase
{
public:
    // 对位基准 ContextKeyOrExpr.create：归一化（去 True/False、展平、排序去重、消解冗余）。
    static ContextKeyExpression create(const QList<ContextKeyExpression> &exprs, bool extraRedundantCheck = true);
    explicit ContextKeyOrExpr(const QList<ContextKeyExpression> &exprs)
        : ContextKeyExprBase(ContextKeyExprType::Or, {}), m_exprs(exprs)
    {
    }
    int cmp(const IContextKeyExpression *other) const override;
    bool equals(const IContextKeyExpression *other) const override;
    bool evaluate(const IContext &context) const override
    {
        for (const auto &e : m_exprs)
            if (e && e->evaluate(context))
                return true;
        return false;
    }
    QString serialize() const override;
    QStringList keys() const override;
    ContextKeyExpression substituteConstants() const override;
    ContextKeyExpression map(IContextKeyExprMapper &mapFnc) const override;
    ContextKeyExpression negate() const override;

    const QList<ContextKeyExpression> &exprs() const { return m_exprs; }

private:
    QList<ContextKeyExpression> m_exprs;
};

// 对位基准 contextkey.ts:580 abstract class ContextKeyExpr（静态工厂/反序列化集合）。
class ContextKeyExpr
{
public:
    static ContextKeyExpression falseExpr() { return ContextKeyFalseExpr::instance(); }
    static ContextKeyExpression trueExpr() { return ContextKeyTrueExpr::instance(); }
    static ContextKeyExpression has(const QString &key) { return ContextKeyDefinedExpr::create(key); }
    static ContextKeyExpression equals(const QString &key, const QVariant &value)
    {
        return ContextKeyEqualsExpr::create(key, value);
    }
    static ContextKeyExpression notEquals(const QString &key, const QVariant &value)
    {
        return ContextKeyNotEqualsExpr::create(key, value);
    }
    static ContextKeyExpression notExpr(const QString &key) { return ContextKeyNotExpr::create(key); }
    static ContextKeyExpression regex(const QString &key, const QRegularExpression &regexp)
    {
        return ContextKeyRegexExpr::create(key, regexp);
    }
    static ContextKeyExpression in(const QString &key, const QString &valueKey)
    {
        return ContextKeyInExpr::create(key, valueKey);
    }
    static ContextKeyExpression notIn(const QString &key, const QString &valueKey)
    {
        return ContextKeyNotInExpr::create(key, valueKey);
    }
    static ContextKeyExpression greater(const QString &key, const QVariant &value)
    {
        return ContextKeyGreaterExpr::create(key, value);
    }
    static ContextKeyExpression greaterEquals(const QString &key, const QVariant &value)
    {
        return ContextKeyGreaterEqualsExpr::create(key, value);
    }
    static ContextKeyExpression smaller(const QString &key, const QVariant &value)
    {
        return ContextKeySmallerExpr::create(key, value);
    }
    static ContextKeyExpression smallerEquals(const QString &key, const QVariant &value)
    {
        return ContextKeySmallerEqualsExpr::create(key, value);
    }
    static ContextKeyExpression andExpr(const QList<ContextKeyExpression> &exprs)
    {
        return ContextKeyAndExpr::create(exprs);
    }
    static ContextKeyExpression orExpr(const QList<ContextKeyExpression> &exprs)
    {
        return ContextKeyOrExpr::create(exprs);
    }
};

// 对位基准 contextkey.ts:2130 implies(p, q)：可证明 p 蕴含 q 时返回 true。
// 键位解析用它判断一条键位的 when 是否被另一条完全覆盖（覆盖才允许后者替换前者）。
bool implies(const ContextKeyExpression &p, const ContextKeyExpression &q);

// 对位基准 contextkey.ts:2175 allElementsIncluded(p, q)：有序表达式集合 p 的每个元素都能在 q 里找到。
bool allElementsIncluded(const QList<ContextKeyExpression> &p, const QList<ContextKeyExpression> &q);

// 对位基准 contextkey.ts:2002 RawContextKey<T>（基准版，值语义基于 IContext）。
// 与 commands::RawContextKey 并存：此版严格对位基准，消费 IContext。
template <typename T = ContextKeyValue> class RawContextKey
{
public:
    RawContextKey(const QString &key, const T &defaultValue) : m_key(key), m_defaultValue(defaultValue) {}
    const QString &key() const { return m_key; }
    T getValue(const IContext &context) const
    {
        const QVariant v = context.getValue(m_key);
        return v.isValid() ? v.value<T>() : m_defaultValue;
    }

private:
    QString m_key;
    T m_defaultValue;
};

// 对位基准 contextkey.ts:2082 IScopedContextKeyService。
class IScopedContextKeyService
{
public:
    virtual ~IScopedContextKeyService() = default;
};

} // namespace nextpilot::plotscope::contextkey
