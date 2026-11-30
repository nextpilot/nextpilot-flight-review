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

    // 登记一个内置扩展；identifier 重复返回 false。
    bool registerExtension(const ExtensionDescription &description, ExtensionFactory factory);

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
    bool activateExtension(const QString &extensionId, const QStringList &disabledIds, QSet<QString> &stack,
                           QHash<QString, QString> &skipped);

    nextpilot::plotscope::instantiation::InstantiationService &m_services;
    std::map<QString, Entry> m_entries;
    QStringList m_order;
    QStringList m_activatedOrder;
};

} // namespace nextpilot::plotscope::workbench
