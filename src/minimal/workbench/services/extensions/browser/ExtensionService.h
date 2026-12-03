#pragma once

#include "IExtensionService.h"
#include "workbench/common/contributions/IWorkbenchContribution.h"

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
    using ExtensionFactory = std::function<IWorkbenchContribution *()>;

    explicit ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services);
    ~ExtensionService() override;

    // 对位 IExtensionService.initialize()：扫 extensionsDir 并登记候选扩展（声明式 + native）。
    void initialize() override;
    // 登记一个扩展；identifier 重复返回 false。isBuiltin 由 description 携带，
    // core./app. 保留命名空间只放行 isBuiltin=true（边界唯一实现在此）。
    bool registerExtension(const ExtensionDescription &description, ExtensionFactory factory);
    // 彻底移除已登记扩展（区别于 deactivate：deactivate 保留登记以便再次激活）：
    // 先反激活/回收声明面，再从登记表删除，之后可用同一 id 重新 register。
    bool unregisterExtension(const QString &extensionId);

    QHash<QString, QString> activateByEvent(const QString &activationEvent, const QStringList &disabledIds) override;
    bool deactivateExtension(const QString &extensionId) override;
    bool isActivated(const QString &extensionId) const override;
    QStringList getActivatedExtensions() const override;
    QList<ExtensionDescription> getExtensions() const override;

    int registeredCount() const { return static_cast<int>(m_entries.size()); }

private:
    struct Entry
    {
        ExtensionDescription description;
        ExtensionFactory factory;
        std::unique_ptr<IWorkbenchContribution> instance;
    };

    bool matchesActivationEvent(const ExtensionDescription &description, const QString &event) const;
    void bindContributedSurfaces(const ExtensionDescription &description);
    bool activateExtension(const QString &extensionId, const QStringList &disabledIds, QSet<QString> &stack,
                           QHash<QString, QString> &skipped);

    nextpilot::plotscope::instantiation::InstantiationService &m_services;
    std::map<QString, Entry> m_entries;
    QStringList m_order;
    QStringList m_activatedOrder;
    QSet<QString> m_boundSurfaces;
};

} // namespace nextpilot::plotscope::workbench
