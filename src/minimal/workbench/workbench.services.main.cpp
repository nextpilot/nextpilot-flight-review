// Headless 服务装配（对位 VSCode workbench 的 service 装配，供无窗口 CLI 入口复用）。
//
// 与 GUI 的 registerWorkbenchServices()（workbench.common.main.cpp，位于 ps_workbench_browser）不同：
// 这里登记 CLI headless command 需要的**纯 Core service**，局部 ServiceCollection，
// 不引入任何 GUI 符号（Statusbar/Theme/Workbench/ExtensionService）。
// 与 GUI 一致地灌入全局 registerSingleton descriptor 表（kDataEngineServiceId/kRecordersService 等），
// 让命令 handler 经 accessor.get 统一取数；CLI 链本 TU 即可让 contribution 的 Starting
// 阶段构造就位，注册 data.*/script.*/plot.* 业务 command。
//
// 归属独立库 ps_headless_services：只有带 contrib 的 CLI/产品目标链它；零业务壳不链。

#include "workbench/workbench.common.main.h"

#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/instantiation/common/serviceCollection.h"
#include "platform/commands/common/commands.h"
#include "workbench/services/commands/common/commandService.h"
#include "platform/log/common/logService.h"
#include "platform/environment/common/environmentService.h"
#include "workbench/services/configuration/browser/configurationService.h"
#include "workbench/services/extensions/common/extensions.h"

#include <QCoreApplication>

namespace nextpilot::plotscope::workbench {

HeadlessServices initHeadlessServices(const QString &extensionsDir, const QString &workspaceFolder)
{
    using instantiation::ServicesAccessor;
    using instantiation::SyncDescriptor;

    HeadlessServices result;
    result.collection = std::make_shared<instantiation::ServiceCollection>();
    instantiation::ServiceCollection &collection = *result.collection;

    // 对位 Workbench::startup()：把所有 registerSingleton descriptor 灌进容器
    // （含 kDataEngineServiceId / kRecordersService 等自注册领域服务），保证 headless
    // 与 GUI 装配一致——命令 handler 经 accessor.get(kDataEngineServiceId) 统一取数。
    for (const auto &d : instantiation::getSingletonServiceDescriptors())
        d.insert(collection);

    // 命令服务：对位 registerWorkbenchServices 的同名登记——指向进程级 registry，
    // accessor provider 绑定本容器（后续 descriptor 服务也能查到）。由容器管理生命周期。
    collection.set(Extensions::CommandService,
                   SyncDescriptor<commands::ICommandService>([](const ServicesAccessor &accessor) {
                       auto *service = new commands::CommandService(commands::commandsRegistry());
                       service->setAccessorProvider([accessor]() { return accessor; });
                       return service;
                   }));

    // 日志：纯 Core，contribution 构造常取（如 ScriptDebugContribution）。
    collection.set(Extensions::LogService,
                   SyncDescriptor<log::LogService>([](const ServicesAccessor &) { return new log::LogService(); }));

    // 环境 / 工作区：入口级参数（对位 startup 0 段覆盖），供扩展扫描与 workspace 上下文取用。
    const QString resolvedExtensions =
        extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR") : extensionsDir;
    collection.set(Extensions::EnvironmentService,
                   SyncDescriptor<environment::IEnvironmentService>([resolvedExtensions](const ServicesAccessor &) {
                       return new environment::EnvironmentService(environment::EnvironmentService::Options{
                           QCoreApplication::applicationDirPath(), QString(), resolvedExtensions, false});
                   }));
    collection.set(Extensions::WorkspaceService,
                   SyncDescriptor<workspace::IWorkspaceContextService>([workspaceFolder](const ServicesAccessor &) {
                       return new workspace::WorkspaceService(workspaceFolder.isEmpty() ? QStringList{}
                                                                                        : QStringList{workspaceFolder});
                   }));

    result.root = std::make_unique<instantiation::InstantiationService>(result.collection);
    return result;
}

} // namespace nextpilot::plotscope::workbench
