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

#include <QString>
#include <QVariant>
#include <memory>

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
template <typename T> class RawContextKey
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
