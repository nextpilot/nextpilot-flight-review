#include "workbench.common.main.h"

#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/include/InstantiationService.h"
#include "workbench/common/include/WorkbenchServiceIds.h"

#include "platform/configuration/common/ConfigurationService.h"
#include "platform/commands/common/CommandService.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "platform/dialogs/include/dialogs/DialogService.h"
#include "platform/environment/include/environment/IEnvironmentService.h"
#include "platform/log/common/LogService.h"
#include "platform/notification/include/notification/NotificationService.h"
#include "platform/storage/include/storage/StorageService.h"
#include "platform/telemetry/include/telemetry/NullTelemetryService.h"
#include "platform/workspace/include/workspace/WorkspaceService.h"
#include "platform/actions/common/MenuRegistry.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/contrib/settings/browser/ConfigurationService.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "workbench/services/statusbar/browser/StatusbarService.h"
#include "workbench/services/themes/browser/WorkbenchThemeService.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

// 依赖注入照基准：工厂拿容器 accessor 取依赖，不再由组合根 new 好再传引用。
void registerWorkbenchServices()
{
    using instantiation::registerSingleton;
    using instantiation::ServicesAccessor;
    using instantiation::SyncDescriptor;

    registerSingleton(kStorageServiceId, SyncDescriptor<storage::IStorageService>([](const ServicesAccessor &a) {
                          const auto *env = a.get(kEnvironmentServiceId);
                          return new storage::StorageService(env ? env->userDataDir() : QString());
                      }));

    registerSingleton(
        kConfigurationServiceId,
        SyncDescriptor<nextpilot::plotscope::configuration::ConfigurationService>([](const ServicesAccessor &a) {
            const auto *env = a.get(kEnvironmentServiceId);
            const QString dir = env ? env->userDataDir() : QString();
            return new nextpilot::plotscope::configuration::ConfigurationService(
                dir.isEmpty() ? QString() : dir + QStringLiteral("/settings.json"));
        }));

    registerSingleton(kNotificationServiceId,
                      SyncDescriptor<notification::INotificationService>(
                          [](const ServicesAccessor &) { return new notification::NotificationService(); }));

    registerSingleton(kDialogServiceId, SyncDescriptor<dialogs::IDialogService>(
                                            [](const ServicesAccessor &) { return new dialogs::DialogService(); }));

    registerSingleton(kTelemetryServiceId, SyncDescriptor<telemetry::ITelemetryService>([](const ServicesAccessor &) {
                          return new telemetry::NullTelemetryService();
                      }));

    // 对位基准 `workbench.ts`：菜单/视图注册表随工作台实例（provider 表不能跨工作台存活）。
    registerSingleton(kMenuRegistryServiceId,
                      SyncDescriptor<MenuRegistry>([](const ServicesAccessor &) { return new MenuRegistry(); }));
    registerSingleton(kViewRegistryServiceId,
                      SyncDescriptor<ViewRegistry>([](const ServicesAccessor &) { return new ViewRegistry(); }));

    registerSingleton(kLogServiceId,
                      SyncDescriptor<log::LogService>([](const ServicesAccessor &) { return new log::LogService(); }));

    registerSingleton(kCommandServiceId, SyncDescriptor<commands::ICommandService>([](const ServicesAccessor &) {
                          return new commands::CommandService(commands::commandsRegistry());
                      }));

    registerSingleton(kStatusbarSpecServiceId,
                      SyncDescriptor<nextpilot::plotscope::statusbar::StatusbarService>([](const ServicesAccessor &) {
                          return new nextpilot::plotscope::statusbar::StatusbarService();
                      }));

    registerSingleton(kThemeManagerServiceId, SyncDescriptor<WorkbenchThemeService>([](const ServicesAccessor &a) {
                          return new WorkbenchThemeService(*a.get(kConfigurationServiceId), nullptr);
                      }));

    registerSingleton(kConfigSpecServiceId,
                      SyncDescriptor<settings::ConfigurationService>([](const ServicesAccessor &a) {
                          return new settings::ConfigurationService(*a.get(kConfigurationServiceId));
                      }));

    registerSingleton(kExtensionServiceId, SyncDescriptor<IExtensionService>([](const ServicesAccessor &a) {
                          return new ExtensionService(static_cast<instantiation::InstantiationService &>(
                              *a.get(instantiation::kInstantiationServiceId)));
                      }));

    registerSingleton(kWorkspaceServiceId,
                      SyncDescriptor<workspace::IWorkspaceContextService>(
                          [](const ServicesAccessor &) { return new workspace::WorkspaceService(); }));
}

} // namespace nextpilot::plotscope::workbench
