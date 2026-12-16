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
