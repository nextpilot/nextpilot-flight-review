#pragma once

// minimal 壳服务的类型化标识。消费方一律 `services.accessor().get(kXxxId)`，
// 不再用 `getService<T>(QStringLiteral(...))` 字符串 locator。
//
// 标识值只用于容器键与诊断；取用同时校验 ServiceTypeTag<T>。

#include "platform/instantiation/include/ServiceIdentifier.h"
#include "platform/log/common/LogService.h"
#include "platform/configuration/common/ConfigurationService.h"
#include "platform/commands/common/ICommandService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "IExtensionService.h"
#include "IEditorService.h"
#include "platform/theme/common/IThemeService.h"
#include "workbench/common/views/ViewRegistry.h"
#include "platform/actions/common/MenuRegistry.h"
#include "workbench/services/statusbar/browser/StatusbarService.h"
#include "workbench/services/themes/browser/WorkbenchThemeService.h"
#include "workbench/contrib/settings/browser/ConfigurationService.h"

// A0-M7h/M7p：六个 platform 服务面（VSCode 对位）。
#include "workspace/IWorkspaceContextService.h"
#include "environment/IEnvironmentService.h"
#include "notification/INotificationService.h"
#include "dialogs/IDialogService.h"
#include "telemetry/ITelemetryService.h"
#include "storage/IStorageService.h"

namespace nextpilot::plotscope::workbench {

constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::configuration::ConfigurationService>
    kConfigurationServiceId{"vscode.configuration"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::commands::ICommandService>
    kCommandServiceId{"vscode.commands"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::log::LogService> kLogServiceId{
    "vscode.log"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IStatusbarService> kStatusbarServiceId{
    "vscode.statusbar"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IExtensionService> kExtensionServiceId{
    "vscode.extensions"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IViewsService> kViewsReadbackId{"views.readback"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IEditorService> kEditorServiceId{"editor.readback"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<ViewRegistry> kViewRegistryServiceId{"views.registry"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<MenuRegistry> kMenuRegistryServiceId{"actions.menus"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::statusbar::StatusbarService>
    kStatusbarSpecServiceId{"statusbar.specs"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<WorkbenchThemeService> kThemeManagerServiceId{
    "themes.manager"};
// 主题服务读回面（VSCode `vscode.theme`）：编辑器等 contrib 只依赖接口，不碰 WorkbenchThemeService 实现类。
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IThemeService> kThemeServiceId{"vscode.theme"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::workbench::settings::ConfigurationService>
    kConfigSpecServiceId{"settings.config.specs"};

// A0-M7h/M7p：六个 platform 服务的类型化标识。
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::workspace::IWorkspaceContextService>
    kWorkspaceServiceId{"vscode.workspace"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::environment::IEnvironmentService>
    kEnvironmentServiceId{"vscode.environment"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::notification::INotificationService>
    kNotificationServiceId{"vscode.notification"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::dialogs::IDialogService>
    kDialogServiceId{"vscode.dialogs"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::telemetry::ITelemetryService>
    kTelemetryServiceId{"vscode.telemetry"};
// A0-M7p：运行态键值存储（VSCode `IStorageService`）。settings 只放用户配置，UI 运行态走这里。
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::storage::IStorageService>
    kStorageServiceId{"vscode.storage"};

} // namespace nextpilot::plotscope::workbench
