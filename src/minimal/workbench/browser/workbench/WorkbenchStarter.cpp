#include "WorkbenchStarter.h"

#include "Workbench.h"
#include "WorkbenchActions.h"
#include "WorkbenchViewContributions.h"
#include "IExtensionService.h"
#include "IStatusbarService.h"
#include "workbench/common/contributions/IWorkbenchContributionsRegistry.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "workbench/contrib/settings/browser/SettingsContribution.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::instantiation::InstantiationService;

namespace {
// 壳声明本身作为一个内置扩展，供 Ribbon 页/组读取 contributes；无运行期行为。
class ShellContribution final : public IWorkbenchContribution
{
public:
    void initialize(InstantiationService &) override {}
};
} // namespace
using nextpilot::plotscope::instantiation::ServiceTypeTag;

WorkbenchStarter::WorkbenchStarter(const nextpilot::plotscope::product::ProductConfiguration &spec,
                                   const QString &settingsPath)
    : m_spec(spec), m_settingsPath(settingsPath), m_commandService(m_commandsRegistry)
{
}

WorkbenchStarter::~WorkbenchStarter()
{
    // 扩展/贡献的 dispose 可能访问 Workbench 服务，必须在 Workbench 销毁前完成。
    m_extensionService.reset();
    m_contributions.disposeAll();
    m_workbench.reset();
}

bool WorkbenchStarter::registerExtension(const ExtensionDescription &description,
                                         std::function<IWorkbenchContribution *()> factory)
{
    if (description.identifier.isEmpty() || !factory)
    {
        qWarning() << "[WorkbenchStarter] invalid extension registration:" << description.identifier;
        return false;
    }

    if (m_extensionService)
    {
        const bool ok = m_extensionService->registerExtension(description, std::move(factory));
        if (!ok)
            qWarning() << "[WorkbenchStarter] duplicate extension id:" << description.identifier;
        return ok;
    }

    for (const PendingExtension &pending : m_pendingExtensions)
    {
        if (pending.description.identifier == description.identifier)
        {
            qWarning() << "[WorkbenchStarter] duplicate extension id:" << description.identifier;
            return false;
        }
    }

    PendingExtension pending;
    pending.description = description;
    pending.factory = std::move(factory);
    m_pendingExtensions.push_back(std::move(pending));
    return true;
}

IExtensionService *WorkbenchStarter::extensionService() const { return m_extensionService.get(); }

void WorkbenchStarter::startup()
{
    if (m_workbench)
        return;

    // Workbench 先建出来，壳服务（configuration/statusbar/log）才有实例可登记。
    m_workbench = std::make_unique<Workbench>(m_spec, m_settingsPath, m_contributions, m_viewsRegistry);

    auto *workbench = m_workbench.get();
    m_services.registerSingleton(QStringLiteral("vscode.configuration"), &workbench->configuration(),
                                 QStringLiteral("workbench"), 1,
                                 ServiceTypeTag<nextpilot::plotscope::configuration::ConfigurationService>::value());
    m_services.registerSingleton(
        QStringLiteral("vscode.statusbar"),
        static_cast<nextpilot::plotscope::workbench::IStatusbarService *>(&workbench->statusbarService()),
        QStringLiteral("workbench"), 1, ServiceTypeTag<nextpilot::plotscope::workbench::IStatusbarService>::value());
    m_services.registerSingleton(QStringLiteral("vscode.log"), &workbench->log(), QStringLiteral("workbench"), 1,
                                 ServiceTypeTag<nextpilot::plotscope::log::LogService>::value());
    m_services.registerSingleton(QStringLiteral("views.registry"), static_cast<ViewRegistry *>(&m_viewsRegistry),
                                 QStringLiteral("core.workbench.shell"), 1, ServiceTypeTag<ViewRegistry>::value());
    m_services.registerSingleton(QStringLiteral("vscode.commands"),
                                 static_cast<nextpilot::plotscope::commands::ICommandService *>(&m_commandService),
                                 QStringLiteral("workbench"), 1,
                                 ServiceTypeTag<nextpilot::plotscope::commands::ICommandService>::value());

    auto shellDoc = shellContributes();
    shellDoc.owner = QStringLiteral("core.workbench.shell");
    ExtensionDescription shellDescription;
    shellDescription.identifier = shellDoc.owner;
    shellDescription.name = QStringLiteral("Workbench Shell");
    shellDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    shellDescription.contributes = shellDoc;
    m_extensionService = std::make_unique<ExtensionService>(m_services);
    if (!m_extensionService->registerExtension(shellDescription, [] { return new ShellContribution(); }))
        qWarning() << "[WorkbenchStarter] 壳扩展登记失败";
    for (const PendingExtension &pending : m_pendingExtensions)
        if (!m_extensionService->registerExtension(pending.description, pending.factory))
            qWarning() << "[WorkbenchStarter] 扩展登记失败:" << pending.description.identifier;
    m_pendingExtensions.clear();
    m_services.registerSingleton(
        QStringLiteral("vscode.extensions"),
        static_cast<nextpilot::plotscope::workbench::IExtensionService *>(m_extensionService.get()),
        QStringLiteral("workbench"), 1, ServiceTypeTag<nextpilot::plotscope::workbench::IExtensionService>::value());
    m_services.registerSingleton(
        kWorkbenchContributionsRegistryId.name(),
        static_cast<nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry *>(&m_contributions),
        QStringLiteral("core.workbench.shell"), 1,
        ServiceTypeTag<nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry>::value());

    // 骨架自有 Ribbon 页/组、诊断入口与 output/diagnostics provider 随组合根安装。
    m_viewsRegistry.declare(shellDoc);
    if (!declareBuiltinWorkbenchViews(&m_services))
        qWarning() << "[WorkbenchStarter] 工作台内置视图声明失败";
    if (!registerWorkbenchViews(&m_services))
        qWarning() << "[WorkbenchStarter] 工作台内置视图注册失败";

    m_contributions.registerWorkbenchContribution(
        nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution>(
            [] { return new settings::SettingsContribution(); }),
        LifecyclePhase::Ready);
    m_contributions.instantiate(m_services, LifecyclePhase::Starting);

    registerWorkbenchActions(m_menuRegistry, m_commandsRegistry);
    workbench->build(&m_services, m_commandService, m_extensionService.get(), m_menuRegistry);

    m_contributions.instantiate(m_services, LifecyclePhase::Ready);
    m_contributions.instantiate(m_services, LifecyclePhase::Restored);
    m_contributions.instantiate(m_services, LifecyclePhase::Eventually);
}

} // namespace nextpilot::plotscope::workbench
