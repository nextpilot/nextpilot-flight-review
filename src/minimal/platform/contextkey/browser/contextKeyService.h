#pragma once

// 上下文键的三层作用域。
//
// VS Code 的 ContextKeyService 是 scoped 树：子作用域覆盖父作用域。这里简化为固定三层，
// 求值一律从最内层往外查，先命中者胜：
//   Global —— 工作台级键（activity / region / document）。
//   Panel  —— 当前面板的键（view.active、本域状态）。
//   View   —— 当前视图实例的键（选区、游标、临时态），最容易变、也最该被内层覆盖。
//
// overlay（createOverlay）是"一次性叠加的一层"，用于按点求值（如 item.* 的 View 作用域），
// 挂在最内层之上；它不是可写的子作用域，也不持有生命周期。
//
// 规则：键由使用它的 owner 用 `RawContextKey`（见 common/contextkey.h）声明，模块只写自己域内的键；
// 未定义键在 when 中求值为假。

#include "platform/contextkey/common/contextkey.h"

#include <QHash>
#include <QString>
#include <QVariant>

namespace nextpilot::plotscope::commands {

class ContextKeyService final : public IContextKeyService
{
public:
    void set(ContextKeyScope scope, const QString &key, const QVariant &value) override;
    void reset(ContextKeyScope scope, const QString &key) override;
    void clear(ContextKeyScope scope);
    void clearAll();

    // 从最内层（View）到最外层（Global）查找；未定义返回无效 QVariant。
    QVariant getValue(const QString &key) const override;
    bool contains(const QString &key) const;

    // 合并视图（内层覆盖外层），给"一次性拿到全部键"的调用方（诊断/测试/序列化）用。
    QHash<QString, QVariant> merged() const;

    QHash<QString, QVariant> layer(ContextKeyScope scope) const { return m_layers[int(scope)]; }

    // 对位 VSCode `IContextKeyService.createOverlay`：以一份键值叠加在当前服务上，
    // 仅本次求值可见，读不到时回落到本服务；不写进本服务，也不影响宿主快照。
    ContextKeyService createOverlay(const QHash<QString, QVariant> &overlay) const;

    // ---- when 求值职责（对位 VSCode `IContextKeyService.contextMatchesRules`）----
    // when 字符串的编译缓存与求值归上下文服务，不在命令注册表（基准命令表不求值 when）。
    // 装载期只 compile 一次，运行期 evaluate 走已建好的表达式树。
    ContextKeyExpr whenExpr(const QString &source, QString *error = nullptr) const;
    quint64 whenParseCount() const { return m_parseCount; }

    // 对位基准 contextMatchesRules(rules)：编译缓存 + 求值都归服务。
    bool contextMatchesRules(const QString &whenSource, QString *error = nullptr) const override;
    int whenCacheSize() const { return m_whenCache.size(); }

private:
    ContextKeyExpr compileCached(const QString &source, QString *error) const;

    // when 编译记录：表达式 + 首次编译的诊断文本。缓存命中时也要回填 error，
    // 否则非法 when 串第二次求值会丢失诊断（诊断可追溯性契约）。
    struct WhenEntry
    {
        ContextKeyExpr expr;
        QString error;
    };

    QHash<QString, QVariant> m_layers[3];
    QHash<QString, QVariant> m_overlay;
    const ContextKeyService *m_parent = nullptr;
    mutable QHash<QString, WhenEntry> m_whenCache;
    mutable quint64 m_parseCount = 0;
};

// 对位 VSCode `IContextKeyService`（createDecorator 服务）：本仓进程级单例访问器，
// 与 `commandsRegistry()` 并列。when 求值统一经此实例，命令注册表不再持有上下文。
ContextKeyService &contextKeyService();

} // namespace nextpilot::plotscope::commands

// ============================================================================
// 基准 contextKeyService.ts 实现类的具名镜像（1:1，字段/构造签名对齐 1.148.0）。
// 与 common/contextkey.h 的表达式镜像层同命名空间；上面 commands::ContextKeyService
// 是历史三层承载（保持不动），此处逐个补齐基准同名实现类。
// C++ 承载差异：Record<string,any> → QHash<QString,QVariant>；IDisposable/监听器省略。
// ============================================================================
namespace nextpilot::plotscope::contextkey {

// 对位基准 contextKeyService.ts:25 Context implements IContext（带父链的键值容器）。
class Context : public IContext
{
public:
    Context(int id, Context *parent) : m_id(id), m_parent(parent) { m_values.insert(QStringLiteral("_contextId"), id); }
    QVariant getValue(const QString &key) const override
    {
        auto it = m_values.constFind(key);
        if (it != m_values.constEnd())
            return it.value();
        return m_parent ? m_parent->getValue(key) : QVariant{};
    }
    virtual bool setValue(const QString &key, const QVariant &value)
    {
        if (m_values.value(key) != value)
        {
            m_values.insert(key, value);
            return true;
        }
        return false;
    }
    virtual bool removeValue(const QString &key)
    {
        if (m_values.contains(key))
        {
            m_values.remove(key);
            return true;
        }
        return false;
    }
    bool hasOwnValue(const QString &key) const { return m_values.contains(key); }
    QHash<QString, QVariant> value() const { return m_values; }
    int id() const { return m_id; }
    Context *parent() const { return m_parent; }
    void setParent(Context *parent) { m_parent = parent; }

protected:
    Context *m_parent;
    QHash<QString, QVariant> m_values;

private:
    int m_id;
};

// 对位基准 contextKeyService.ts:144 NullContext（空上下文单例）。
class NullContext final : public Context
{
public:
    NullContext() : Context(0, nullptr) {}
    static NullContext &instance()
    {
        static NullContext c;
        return c;
    }
    bool setValue(const QString &, const QVariant &) override { return false; }
    bool removeValue(const QString &) override { return false; }
    QVariant getValue(const QString &) const override { return {}; }
};

// 对位基准 contextKeyService.ts:177 ConfigAwareContextValuesContainer。
// 基准以 TernarySearchTree 承载 config.* 键、订阅配置变更；本仓以 QHash 承载、配置刷新入口保留。
class ConfigAwareContextValuesContainer final : public Context
{
public:
    ConfigAwareContextValuesContainer(int id, Context *parent) : Context(id, parent) {}
    // 对位基准 configurationService.onDidChangeConfiguration 的 config. 键刷新。
    void updateConfigurationValue(const QString &key, const QVariant &value)
    {
        m_configValues.insert(key, value);
        Context::setValue(QStringLiteral("config.") + key, value);
    }

private:
    QHash<QString, QVariant> m_configValues;
};

// 对位基准 contextKeyService.ts:303 SimpleContextKeyChangeEvent。
class SimpleContextKeyChangeEvent final : public IContextKeyChangeEvent
{
public:
    explicit SimpleContextKeyChangeEvent(const QString &key) : m_key(key) {}
    bool affectsSomeKeys(const QStringList &keys) const override { return keys.contains(m_key); }

private:
    QString m_key;
};

// 对位基准 contextKeyService.ts:313 ArrayContextKeyChangeEvent。
class ArrayContextKeyChangeEvent final : public IContextKeyChangeEvent
{
public:
    explicit ArrayContextKeyChangeEvent(const QStringList &keys) : m_keys(keys) {}
    bool affectsSomeKeys(const QStringList &keys) const override
    {
        for (const auto &k : keys)
            if (m_keys.contains(k))
                return true;
        return false;
    }

private:
    QStringList m_keys;
};

// 对位基准 contextKeyService.ts:328 CompositeContextKeyChangeEvent。
class CompositeContextKeyChangeEvent final : public IContextKeyChangeEvent
{
public:
    explicit CompositeContextKeyChangeEvent(const QList<IContextKeyChangeEvent *> &events) : m_events(events) {}
    bool affectsSomeKeys(const QStringList &keys) const override
    {
        for (const auto *e : m_events)
            if (e && e->affectsSomeKeys(keys))
                return true;
        return false;
    }

private:
    QList<IContextKeyChangeEvent *> m_events;
};

// 对位基准 contextKeyService.ts:273 ContextKey<T>（写键句柄：绑定 service + key + 默认值）。
template <typename T = ContextKeyValue> class ContextKey : public IContextKey<T>
{
public:
    ContextKey(IContext *service, const QString &key, const T &defaultValue)
        : m_service(service), m_key(key), m_defaultValue(defaultValue)
    {
    }
    void set(const T &value) override
    {
        if (auto *ctx = dynamic_cast<Context *>(m_service))
            ctx->setValue(m_key, QVariant::fromValue(value));
    }
    void reset() override
    {
        if (auto *ctx = dynamic_cast<Context *>(m_service))
            ctx->removeValue(m_key);
    }
    bool get() const override { return m_service ? m_service->getValue(m_key).template value<T>() : m_defaultValue; }

private:
    IContext *m_service;
    QString m_key;
    T m_defaultValue;
};

// 对位基准 contextKeyService.ts:627 OverlayContext（parent + 一次性 overlay 的读视图）。
class OverlayContext final : public IContext
{
public:
    OverlayContext(IContext *parent, const QHash<QString, QVariant> &overlay) : m_parent(parent), m_overlay(overlay) {}
    QVariant getValue(const QString &key) const override
    {
        auto it = m_overlay.constFind(key);
        if (it != m_overlay.constEnd())
            return it.value();
        return m_parent ? m_parent->getValue(key) : QVariant{};
    }

private:
    IContext *m_parent;
    QHash<QString, QVariant> m_overlay;
};

// 对位基准 contextKeyService.ts:343 AbstractContextKeyService（服务基类：contextId + 变更通知）。
// 本仓 commands::IContextKeyService 是完整读写契约；此基类保留基准的 id/通知语义骨架。
class AbstractContextKeyService
{
public:
    explicit AbstractContextKeyService(int myContextId) : m_contextId(myContextId) {}
    virtual ~AbstractContextKeyService() = default;
    int contextId() const { return m_contextId; }

protected:
    int m_contextId;
};

// 对位基准 contextKeyService.ts:544 ScopedContextKeyService（子作用域服务，挂 parent + domNode）。
class ScopedContextKeyService : public AbstractContextKeyService
{
public:
    ScopedContextKeyService(AbstractContextKeyService *parent, IContextKeyServiceTarget *domNode)
        : AbstractContextKeyService(0), m_parent(parent), m_domNode(domNode)
    {
    }

protected:
    AbstractContextKeyService *m_parent;
    IContextKeyServiceTarget *m_domNode;
};

// 对位基准 contextKeyService.ts:636 OverlayContextKeyService（叠加 parent + overlay 的只读服务）。
class OverlayContextKeyService : public AbstractContextKeyService
{
public:
    OverlayContextKeyService(AbstractContextKeyService *parent, const QHash<QString, QVariant> &overlay)
        : AbstractContextKeyService(0), m_overlay(overlay)
    {
        m_context = std::make_unique<OverlayContext>(nullptr, m_overlay);
        (void)parent;
    }
    QVariant getValue(const QString &key) const { return m_context->getValue(key); }

private:
    QHash<QString, QVariant> m_overlay;
    std::unique_ptr<OverlayContext> m_context;
};

} // namespace nextpilot::plotscope::contextkey
