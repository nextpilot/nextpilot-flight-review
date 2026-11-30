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

} // namespace nextpilot::plotscope::workbench
