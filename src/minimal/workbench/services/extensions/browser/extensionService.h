#pragma once

#include "workbench/services/extensions/common/extensions.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "workbench/services/extensions/common/extensionsRegistry.h"
#include "workbench/common/contributions.h"

#include <QSet>
#include <QStringList>

#include <functional>
#include <map>
#include <memory>

namespace nextpilot::plotscope::workbench {

// minimal 的内置扩展运行时：登记描述 + 工厂，按 activationEvents 激活。
// 独立的 extension host 进程/RPC 不在本类职责内；本类只负责同进程内置扩展。
class ExtensionService final : public IExtensionService
{
public:
    // 对位基准 `IConstructorSignature`：工厂拿 ServicesAccessor 在构造期注入依赖，
    // 不再有 initialize 后置钩子。
    using ExtensionFactory =
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)>;

    explicit ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services);
    ~ExtensionService() override;

    // 对位 IExtensionService.initialize()：扫 extensionsDir 并登记候选扩展（声明式 + native）。
    void initialize() override;
    // 登记一个扩展；identifier 重复返回 false。isBuiltin 由 description 携带，
    // core./app. 保留命名空间只放行 isBuiltin=true（边界唯一实现在此）。
    bool registerExtension(const IExtensionDescription &description, ExtensionFactory factory);
    // 彻底移除已登记扩展（区别于 deactivate：deactivate 保留登记以便再次激活）：
    // 先反激活/回收声明面，再从登记表删除，之后可用同一 id 重新 register。
    bool unregisterExtension(const QString &extensionId);

    QHash<QString, QString> activateByEvent(const QString &activationEvent, const QStringList &disabledIds) override;
    bool deactivateExtension(const QString &extensionId) override;
    bool isActivated(const QString &extensionId) const override;
    QStringList getActivatedExtensions() const override;
    QList<IExtensionDescription> getExtensions() const override;

    int registeredCount() const { return static_cast<int>(m_entries.size()); }

private:
    struct Entry
    {
        ExtensionFactory factory;
        std::unique_ptr<IWorkbenchContribution> instance;
    };

    void bindContributedSurfaces(const IExtensionDescription &description);
    // 对位基准 `AbstractExtensionService._doHandleExtensionPoints`：从受影响扩展的
    // rawContributions 键算出受影响的扩展点，再用全部扩展描述重建这些点的声明集。
    // 基准的 onlyResolverExtensionPoints 分支随 canHandleResolver 一并省略（见承载差异）。
    void doHandleExtensionPoints(const QList<IExtensionDescription> &affectedExtensions);
    // 对位基准 `AbstractExtensionService._handleExtensionPoint`：为一个点构造 IExtensionPointUser 集。
    static void handleExtensionPoint(ExtensionPoint &extensionPoint,
                                     const QList<IExtensionDescription> &availableExtensions,
                                     const std::function<void(const IMessage &)> &messageHandler);
    // 对位基准 `AbstractExtensionService._handleExtensionPointMessage`：按 severity 落日志。
    static void handleExtensionPointMessage(const IMessage &msg);
    bool activateExtension(const QString &extensionId, const QStringList &disabledIds, QSet<QString> &stack,
                           QHash<QString, QString> &skipped);

    nextpilot::plotscope::instantiation::InstantiationService &m_services;
    // 对位基准 `ExtensionService._registry`：扩展描述集合与「激活事件 → 扩展」反向索引的唯一持有者。
    // 扩展的工厂与实例留在 m_entries（基准同：描述归 registry，实例归服务）。
    std::unique_ptr<IActivationEventsReader> m_activationEventsReader;
    ExtensionDescriptionRegistry m_registry;
    std::map<QString, Entry> m_entries;
    QStringList m_activatedOrder;
    QSet<QString> m_boundSurfaces;
};

} // namespace nextpilot::plotscope::workbench
