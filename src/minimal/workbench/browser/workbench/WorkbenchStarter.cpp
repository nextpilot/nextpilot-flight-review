#include "WorkbenchStarter.h"

#include "Workbench.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "WorkbenchActions.h"
#include "WorkbenchViewContributions.h"
#include "BuiltinExtensions.h"
#include "IExtensionService.h"
#include "IStatusbarService.h"
#include "workbench/common/contributions/IWorkbenchContributionsRegistry.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "environment/IEnvironmentService.h"
#include "workbench/contrib/settings/browser/MinimalConfigurationService.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workspace/WorkspaceService.h"
#include "environment/EnvironmentService.h"
#include "storage/StorageService.h"
#include "notification/NotificationService.h"
#include "dialogs/HeadlessDialogService.h"
#include "telemetry/NoopTelemetryService.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::instantiation::ServiceTypeTag;

WorkbenchStarter::WorkbenchStarter(const nextpilot::plotscope::product::ProductConfiguration &spec,
                                   const QString &settingsPath, const QString &extensionsDir,
                                   BuiltinRegistrar builtinRegistrar)
    : m_spec(spec), m_settingsPath(settingsPath), m_extensionsDir(extensionsDir),
      m_builtinRegistrar(std::move(builtinRegistrar)), m_commandService(m_commandsRegistry)
{
    // environment 无上层依赖，构造即装配：扩展扫描根在 startup 时由 ExtensionService 从
    // 容器取该服务（--extensions-dir / PS_EXTENSIONS_DIR 在这里注入，唯一权威）。
    m_environmentService = std::make_unique<environment::EnvironmentService>(environment::EnvironmentService::Options{
        QCoreApplication::applicationDirPath(),
        m_settingsPath.isEmpty() ? QString() : QFileInfo(m_settingsPath).absolutePath(),
        m_extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR") : m_extensionsDir, false});
    m_services.registerSingleton(
        kEnvironmentServiceId.name(), static_cast<environment::IEnvironmentService *>(m_environmentService.get()),
        QStringLiteral("platform"), 1, ServiceTypeTag<environment::IEnvironmentService>::value());
    // 运行态键值存储（VSCode `IStorageService` 对位）：目录由 environment 注入，
    // 服务自身不反查 platform 服务（L3 同层不做横向依赖）。
    m_storageService = std::make_unique<storage::StorageService>(m_environmentService->userDataDir());
    m_services.registerSingleton(kStorageServiceId.name(),
                                 static_cast<storage::IStorageService *>(m_storageService.get()),
                                 QStringLiteral("platform"), 1, ServiceTypeTag<storage::IStorageService>::value());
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
    ExtensionDescription external = description;
    external.isBuiltin = false;
    return queueOrRegister(std::move(external), std::move(factory), false);
}

bool WorkbenchStarter::registerBuiltinExtension(const ExtensionDescription &description,
                                                std::function<IWorkbenchContribution *()> factory)
{
    ExtensionDescription builtin = description;
    builtin.isBuiltin = true;
    return queueOrRegister(std::move(builtin), std::move(factory), true);
}

bool WorkbenchStarter::queueOrRegister(ExtensionDescription description,
                                       std::function<IWorkbenchContribution *()> factory, bool builtin)
{
    // 外部扩展的命名空间边界：core/app 是工作台内置保留区，外部借用会抢 view/owner/命令。
    if (!builtin && (description.identifier.startsWith(QStringLiteral("core.")) ||
                     description.identifier.startsWith(QStringLiteral("app."))))
    {
        qWarning() << "[WorkbenchStarter] reserved extension id rejected:" << description.identifier;
        return false;
    }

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
    pending.description = std::move(description);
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
    m_workspaceService = std::make_unique<workspace::WorkspaceService>(
        m_spec.workspaceFolder.isEmpty() ? QStringList{} : QStringList{m_spec.workspaceFolder});
    m_services.registerSingleton(
        kWorkspaceServiceId.name(), static_cast<workspace::IWorkspaceContextService *>(m_workspaceService.get()),
        QStringLiteral("platform"), 1, ServiceTypeTag<workspace::IWorkspaceContextService>::value());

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

    // 扩展运行时先于内置清单创建：标准内置/产品内置都经它挂声明面。
    m_extensionService = std::make_unique<ExtensionService>(m_services);
    m_services.registerSingleton(
        QStringLiteral("vscode.extensions"),
        static_cast<nextpilot::plotscope::workbench::IExtensionService *>(m_extensionService.get()),
        QStringLiteral("workbench"), 1, ServiceTypeTag<nextpilot::plotscope::workbench::IExtensionService>::value());
    m_services.registerSingleton(
        kWorkbenchContributionsRegistryId.name(),
        static_cast<nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry *>(&m_contributions),
        QStringLiteral("core.workbench.shell"), 1,
        ServiceTypeTag<nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry>::value());

    // 内置装配只有两处清单：标准内置（shell/builtinViews/Settings）与产品内置（files）。
    // 入口不再逐 feature 写注册；新增内置功能只改对应清单。
    registerStandardBuiltinExtensions(*this);
    if (m_builtinRegistrar)
        m_builtinRegistrar(*this);

    // 骨架自有 Ribbon 页/组与 Problems/Output provider 随组合根安装；
    // shell 的视图声明已由 ExtensionService 在登记时统一挂载，这里不再重复 declare。
    if (!registerWorkbenchViews(&m_services))
        qWarning() << "[WorkbenchStarter] 工作台内置视图注册失败";

    // 顺序是防抢注的关键：core 的 Starting contribution 先 declare 占位，随后才登记外部扩展。
    m_contributions.instantiate(m_services, LifecyclePhase::Starting);

    // 外部扩展最后登记：core contribution 已占 id/owner，外部只能落在自己的命名空间。
    for (const PendingExtension &pending : m_pendingExtensions)
        if (!m_extensionService->registerExtension(pending.description, pending.factory))
            qWarning() << "[WorkbenchStarter] 扩展登记失败:" << pending.description.identifier;
    m_pendingExtensions.clear();

    // 产品无关的第三步：启动扩展服务。扫描/登记归 ExtensionService（对位它的 initialize），
    // 组合根只负责在正确时机调用它——入口换产品时不必记得自己扫扩展。
    m_extensionService->initialize();

    registerWorkbenchActions(m_menuRegistry, m_commandsRegistry);
    workbench->build(&m_services, m_commandService, m_extensionService.get(), m_menuRegistry);

    m_contributions.instantiate(m_services, LifecyclePhase::Ready);
    m_contributions.instantiate(m_services, LifecyclePhase::Restored);
    m_contributions.instantiate(m_services, LifecyclePhase::Eventually);
}

} // namespace nextpilot::plotscope::workbench
