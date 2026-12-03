#pragma once

// 命令唯一注册表（纯数据 + 求值，无 Widgets）。
//
// 契约（D7 / D8 / D15）：
//   - 命令的权威清单只在这里；Ribbon 组、命令面板、上下文菜单、键位、视图标题栏都只是**挂载点**。
//   - `when` 在装载期编译成不可变表达式树并缓存，运行期只求值、不再解析字符串。
//   - 上下文分 Global / Panel / View 三层作用域（见 ContextKeyService），内层覆盖外层。
//   - 解析失败的 when 折成恒假并留 error，调用方把它送进诊断面板，不静默通过。
//
// 命令＝描述 + handler（VSCode 口径）：`contributes.commands` 给描述，
// `registerCommand(id, handler)` 给可执行面；两者同一个 id 空间，缺 handler 即不可执行。
// command 库保持纯契约：不认识业务意图层、不链 contrib、无 Widgets。

#include "platform/commands/common/ICommandService.h"
#include "base/common/Result.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <functional>
#include <utility>

#include "contextkey/ContextKeyService.h"
#include "contextkey/ContextKeyExpr.h"

namespace nextpilot::plotscope::commands {

// VSCode `CommandsRegistry.registerCommand` 的 handler 形态：入参即 args，返回结果。
using CommandHandler = ::nextpilot::plotscope::commands::CommandHandler;

class CommandsRegistry
{
public:
    // VSCode `CommandsRegistry.registerCommand`：id → handler，先到者为准；
    // 与描述表共用同一个 id 空间，不再有第二张执行表。
    bool registerCommand(const QString &id, CommandHandler handler);
    bool unregisterCommand(const QString &id);
    bool hasHandler(const QString &id) const;

    // 只按 handler 执行（VSCode 口径：没注册 handler 的命令不可执行）。
    bool executeById(const QString &id, const QVariantMap &args,
                     nextpilot::plotscope::foundation::Result<QVariant> *out, QString *error) const;

    // 已登记 handler 的 id，排序后返回。
    QStringList commandIds() const;
    bool contains(const QString &id) const { return hasHandler(id); }
    int count() const { return m_handlers.size(); }

    // 命令展示元数据：与 handler 同 id 空间、同一张命令表的另一半。
    bool addCommandMetadata(const CommandMetadata &metadata);
    int removeCommandMetadata(const QString &owner);
    // 指针指向内部 QList 元素，增删元数据后失效；仅用于即时读取。
    const CommandMetadata *getCommandMetadata(const QString &id) const;
    QList<CommandMetadata> commandMetadata() const { return m_metadata; }

    // 上下文：默认写 Global 层；需要分层时显式给 scope。
    void setContextValue(const QString &key, const QVariant &value);
    void setContextValue(ContextKeyScope scope, const QString &key, const QVariant &value);
    QVariant contextValue(const QString &key) const;
    QHash<QString, QVariant> contextValues() const { return m_context.merged(); }
    // VSCode 对位：命令表不拥有上下文键服务，这里只读回工作台共享的那一份；
    // RawContextKey 的 set/reset 需要可写引用，故另给非常量入口。
    const ContextKeyService &contextKeyService() const { return m_context; }
    ContextKeyService &contextKeyService() { return m_context; }
    void clearContext();

    // 只执行 handler；可见性/条件由 MenuRegistry 的命令元数据在工作台入口求值。
    bool execute(const QString &id, QString *error = nullptr);

    // 缓存证据：累计解析次数 / 缓存条目数。相同 when 串只解析一次。
    quint64 whenParseCount() const { return m_parseCount; }
    int whenCacheSize() const { return m_whenCache.size(); }

    // 菜单/视图的 when 仍是字符串（MenuRegistry 存数据），工作台侧按串取同一份编译结果；
    // 求值一律走 `ContextKeyExpr::evaluate`，局部键用 `ContextKeyService::createOverlay`
    // 叠加——VSCode 没有"表达式 + 键值表"的静态求值入口。
    ContextKeyExpr whenExpr(const QString &source, QString *error = nullptr);

private:
    QHash<QString, CommandHandler> m_handlers;
    QList<CommandMetadata> m_metadata;
    ContextKeyService m_context;
    ContextKeyExpr compileCached(const QString &source, QString *error);
    QHash<QString, ContextKeyExpr> m_whenCache;
    quint64 m_parseCount = 0;
};

// 对位 VSCode `export const CommandsRegistry`：模块级单例，不是服务。
CommandsRegistry &commandsRegistry();

} // namespace nextpilot::plotscope::commands
