#include "WorkbenchStarter.h"

#include "Workbench.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "WorkbenchActions.h"
#include "WorkbenchViewContributions.h"
#include "IExtensionService.h"
#include "IStatusbarService.h"
#include "workbench/common/contributions/IWorkbenchContributionsRegistry.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "workbench/contrib/settings/browser/SettingsContribution.h"
#include "workbench/contrib/settings/browser/SettingsEditorProvider.h"
#include "workbench/contrib/settings/browser/MinimalConfigurationService.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workspace/WorkspaceService.h"
#include "environment/EnvironmentService.h"
#include "notification/NotificationService.h"
#include "dialogs/HeadlessDialogService.h"
#include "telemetry/NoopTelemetryService.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>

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
    // IKZ621：factory 可空（纯声明扩展只 mount contributes，激活时直接 active）。
    if (description.identifier.isEmpty())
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
    m_services.registerSingleton(kMenuRegistryServiceId.name(), &m_menuRegistry, QStringLiteral("core.workbench.shell"),
                                 1, ServiceTypeTag<MenuRegistry>::value());
    m_services.registerSingleton(kStatusbarSpecServiceId.name(), &workbench->statusbarService(),
                                 QStringLiteral("workbench"), 1,
                                 ServiceTypeTag<nextpilot::plotscope::statusbar::StatusbarService>::value());
    m_services.registerSingleton(kThemeManagerServiceId.name(), workbench->themeManager(), QStringLiteral("workbench"),
                                 1, ServiceTypeTag<ThemeManager>::value());
    m_minimalConfiguration = std::make_shared<settings::MinimalConfigurationService>(workbench->configuration());
    m_services.registerSingleton(kConfigSpecServiceId.name(), m_minimalConfiguration.get(),
                                 QStringLiteral("core.settings"), 1,
                                 ServiceTypeTag<settings::MinimalConfigurationService>::value());
    m_services.registerSingleton(QStringLiteral("vscode.commands"),
                                 static_cast<nextpilot::plotscope::commands::ICommandService *>(&m_commandService),
                                 QStringLiteral("workbench"), 1,
                                 ServiceTypeTag<nextpilot::plotscope::commands::ICommandService>::value());

    // A0-M7h：五个 VSCode platform 服务面。组合根持有实例，容器只存借用裸指针。
    m_workspaceService = std::make_unique<workspace::WorkspaceService>();
    if (!m_spec.workspaceFolder.isEmpty())
        m_workspaceService->setWorkspaceFolders({m_spec.workspaceFolder});
    m_services.registerSingleton(kWorkspaceServiceId.name(),
                                 static_cast<workspace::IWorkspaceService *>(m_workspaceService.get()),
                                 QStringLiteral("platform"), 1, ServiceTypeTag<workspace::IWorkspaceService>::value());

    m_environmentService = std::make_unique<environment::EnvironmentService>(environment::EnvironmentService::Options{
        QCoreApplication::applicationDirPath(),                                          // appRoot
        m_settingsPath.isEmpty() ? QString() : QFileInfo(m_settingsPath).absolutePath(), // userDataDir
        qEnvironmentVariable("PS_EXTENSIONS_DIR"), // extensionsDir：入口 --extensions-dir 优先，此处给环境变量默认
        m_spec.displayName.isEmpty() ? QStringLiteral("PlotScope") : m_spec.displayName,
        m_spec.version.isEmpty() ? QStringLiteral("0.0.0") : m_spec.version,
        false // isDevelopment
    });
    m_services.registerSingleton(
        kEnvironmentServiceId.name(), static_cast<environment::IEnvironmentService *>(m_environmentService.get()),
        QStringLiteral("platform"), 1, ServiceTypeTag<environment::IEnvironmentService>::value());

    m_notificationService = std::make_unique<notification::NotificationService>();
    m_services.registerSingleton(
        kNotificationServiceId.name(), static_cast<notification::INotificationService *>(m_notificationService.get()),
        QStringLiteral("platform"), 1, ServiceTypeTag<notification::INotificationService>::value());

    m_dialogService = std::make_unique<dialogs::HeadlessDialogService>();
    m_services.registerSingleton(kDialogServiceId.name(), static_cast<dialogs::IDialogService *>(m_dialogService.get()),
                                 QStringLiteral("platform"), 1, ServiceTypeTag<dialogs::IDialogService>::value());

    m_telemetryService = std::make_unique<telemetry::NoopTelemetryService>();
    m_services.registerSingleton(kTelemetryServiceId.name(),
                                 static_cast<telemetry::ITelemetryService *>(m_telemetryService.get()),
                                 QStringLiteral("platform"), 1, ServiceTypeTag<telemetry::ITelemetryService>::value());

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

    // 工作台内置视图与 Settings 也是内置扩展：声明走同一条 binder，不手写 declare。
    ExtensionDescription builtinViewsDescription;
    builtinViewsDescription.identifier = QStringLiteral("core.workbench");
    builtinViewsDescription.name = QStringLiteral("Workbench Builtin Views");
    builtinViewsDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    builtinViewsDescription.contributes = builtinWorkbenchViewContributes();
    if (!m_extensionService->registerExtension(builtinViewsDescription, [] { return new ShellContribution(); }))
        qWarning() << "[WorkbenchStarter] 内置视图扩展登记失败";

    ExtensionDescription settingsDescription;
    settingsDescription.identifier = QStringLiteral("core.settings");
    settingsDescription.name = QStringLiteral("Settings");
    settingsDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    ContributedCustomEditor settingsEditor;
    settingsEditor.viewType = settings::SettingsEditorProvider::viewType();
    settingsEditor.displayName = QStringLiteral("设置");
    settingsEditor.priority = -10;
    ContributedEditorSelector settingsSelector;
    settingsSelector.mime = QStringLiteral("application/json");
    settingsEditor.selector.append(settingsSelector);
    settingsDescription.contributes.customEditors.append(settingsEditor);
    ContributedCommand settingsCommand;
    settingsCommand.command = QStringLiteral("workbench.action.openSettings");
    settingsCommand.title = QStringLiteral("打开设置");
    settingsCommand.category = QStringLiteral("首选项");
    settingsDescription.contributes.commands.append(settingsCommand);
    CommandPaletteMenuItem settingsPaletteItem;
    settingsPaletteItem.command = settingsCommand.command;
    settingsDescription.contributes.commandPalette.append(settingsPaletteItem);
    if (!m_extensionService->registerExtension(settingsDescription, [configuration = m_minimalConfiguration] {
            return new settings::SettingsContribution(configuration);
        }))
        qWarning() << "[WorkbenchStarter] 设置扩展登记失败";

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

    // 骨架自有 Ribbon 页/组与 Problems/Output provider 随组合根安装；
    // shell 的视图声明已由 ExtensionService 在登记时统一挂载，这里不再重复 declare。
    if (!registerWorkbenchViews(&m_services))
        qWarning() << "[WorkbenchStarter] 工作台内置视图注册失败";

    m_contributions.instantiate(m_services, LifecyclePhase::Starting);

    registerWorkbenchActions(m_menuRegistry, m_commandsRegistry);
    workbench->build(&m_services, m_commandService, m_extensionService.get(), m_menuRegistry);

    m_contributions.instantiate(m_services, LifecyclePhase::Ready);
    m_contributions.instantiate(m_services, LifecyclePhase::Restored);
    m_contributions.instantiate(m_services, LifecyclePhase::Eventually);
}

} // namespace nextpilot::plotscope::workbench
