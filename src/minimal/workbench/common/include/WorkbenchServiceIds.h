#pragma once

// minimal 壳服务的类型化标识。消费方一律 `services.accessor().get(kXxxId)`，
// 不再用 `getService<T>(QStringLiteral(...))` 字符串 locator。
//
// 标识值只用于容器键与诊断；取用同时校验 ServiceTypeTag<T>。

#include "ServiceIdentifier.h"
#include "configuration/ConfigurationService.h"
#include "commands/ICommandService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "IExtensionService.h"
#include "IEditorService.h"
#include "workbench/common/views/ViewRegistry.h"
#include "platform/actions/common/MenuRegistry.h"
#include "workbench/services/statusbar/browser/StatusbarService.h"
#include "workbench/services/themes/browser/ThemeManager.h"
#include "workbench/contrib/settings/browser/MinimalConfigurationService.h"

namespace nextpilot::plotscope::workbench {

constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::configuration::ConfigurationService>
    kConfigurationServiceId{"vscode.configuration"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::commands::ICommandService>
    kCommandServiceId{"vscode.commands"};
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
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<ThemeManager> kThemeManagerServiceId{"themes.manager"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<
    nextpilot::plotscope::workbench::settings::MinimalConfigurationService>
    kConfigSpecServiceId{"settings.config.specs"};

} // namespace nextpilot::plotscope::workbench
