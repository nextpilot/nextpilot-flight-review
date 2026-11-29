#pragma once

// 命令唯一注册表（纯数据 + 求值，无 Widgets）。
//
// 契约（D7 / D8 / D15）：
//   - 命令的权威清单只在这里；Ribbon 组、命令面板、上下文菜单、键位、视图标题栏都只是**挂载点**。
//   - `when` 在装载期编译成不可变表达式树并缓存，运行期只求值、不再解析字符串。
//   - 上下文分 Shell / Panel / View 三层作用域（见 ContextKeyService），内层覆盖外层。
//   - 解析失败的 when 折成恒假并留 error，调用方把它送进诊断面板，不静默通过。
//
// 命令＝描述 + handler（VSCode 口径）：`contributes.commands` 给描述，
// `registerCommand(id, handler)` 给可执行面；两者同一个 id 空间，缺 handler 即不可执行。
// command 库保持纯契约：不认识 IIntentExecutor、不链 intent、无 Widgets。

#include "Result.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <functional>
#include <utility>

#include "command/ContextKeyService.h"
#include "command/ContextKeyExpr.h"

namespace nextpilot::plotscope::command {

struct CommandDescriptor
{
    QString id;
    QString title;
    QString category;
    QString icon;
    QString when;     // 空 = 总是可用；语法见 ContextKeyExpr.h
    QString shortcut; // 展示用默认键位；实际绑定由 KeybindingRegistry 管理
    QString provider;

    std::function<QString()> disabledReason; // 返回非空即禁用（动态原因）
};

// VSCode `CommandsRegistry.registerCommand` 的 handler 形态：入参即 args，返回结果。
using CommandHandler = std::function<nextpilot::plotscope::foundation::Result<QVariant>(const QVariantMap &args)>;

class CommandsRegistry
{
public:
    bool add(const CommandDescriptor &command);
    // 移除命令（owner 卸载时整批撤注册项，避免悬空引用）。命中返回 true。
    bool remove(const QString &id);
    // VSCode `CommandsRegistry.registerCommand`：id → handler，先到者为准；
    // 与描述表共用同一个 id 空间，不再有第二张执行表。
    bool registerCommand(const QString &id, CommandHandler handler);
    bool unregisterCommand(const QString &id);
    bool hasHandler(const QString &id) const;

    // 只按 handler 执行（VSCode 口径：没注册 handler 的命令不可执行）。
    bool executeById(const QString &id, const QVariantMap &args,
                     nextpilot::plotscope::foundation::Result<QVariant> *out, QString *error) const;

    // 已登记 id（描述表 ∪ handler 表），排序后返回。
    QStringList commandIds() const;

    bool contains(const QString &id) const;
    const CommandDescriptor *find(const QString &id) const;
    QList<CommandDescriptor> commands() const { return m_commands; }
    int count() const { return m_commands.size(); }

    // 上下文：默认写 Shell 层；需要分层时显式给 scope。
    void setContextValue(const QString &key, const QVariant &value);
    void setContextValue(ContextKeyScope scope, const QString &key, const QVariant &value);
    QVariant contextValue(const QString &key) const;
    QHash<QString, QVariant> contextValues() const { return m_context.merged(); }
    // VSCode 对位：命令表不拥有上下文键服务，这里只读回壳共享的那一份；
    // RawContextKey 的 set/reset 需要可写引用，故另给非常量入口。
    const ContextKeyService &contextKeyService() const { return m_context; }
    ContextKeyService &contextKeyService() { return m_context; }
    void clearContext();

    // 执行前同时检查 when 与 disabledReason，再调 handler；失败时 error 写原因。
    bool execute(const QString &id, QString *error = nullptr);

    // 只判可见/可用，不执行。
    bool isAvailable(const QString &id, QString *reason = nullptr) const;

    // 某条命令编译后的 when（未登记时返回恒真表达式）。
    const ContextKeyExpr &whenFor(const QString &id) const;

    // 缓存证据：累计解析次数 / 缓存条目数。相同 when 串只解析一次。
    quint64 whenParseCount() const { return m_parseCount; }
    int whenCacheSize() const { return m_whenCache.size(); }

    // 菜单/视图的 when 仍是字符串（MenuRegistry 存数据），壳侧按串取同一份编译结果；
    // 求值一律走 `ContextKeyExpr::evaluate`，局部键用 `ContextKeyService::createOverlay`
    // 叠加——VSCode 没有"表达式 + 键值表"的静态求值入口。
    ContextKeyExpr whenExpr(const QString &source, QString *error = nullptr);

private:
    ContextKeyExpr compileCached(const QString &source, QString *error);

    QList<CommandDescriptor> m_commands;
    QHash<QString, CommandHandler> m_handlers;
    ContextKeyService m_context;
    QHash<QString, ContextKeyExpr> m_whenById;
    QHash<QString, ContextKeyExpr> m_whenCache;
    quint64 m_parseCount = 0;
};

} // namespace nextpilot::plotscope::command
