#pragma once

// minimal 的组合根：对位 VSCode `workbench.web.main.ts` / `workbench.desktop.main.ts`。
//
// 职责边界：
//   - 创建根 `InstantiationService`，登记全部 workbench 服务；
//   - 创建贡献注册表 / 扩展运行时 / 命令层 / 菜单表；
//   - 最后创建 `Workbench` 并驱动 build 与生命周期阶段。
//
// `Workbench` 只做工作台本体（部件/布局），不再自己建服务。产品入口只给
// `ProductConfiguration`、settings 路径、扩展扫描根与产品内置登记回调，不持有服务容器；
// 外部扩展的扫描/登记归 `ExtensionService::initialize()`，由 startup 在正确时机调用。

#include "ProductConfiguration.h"
#include "workbench/common/contributions/IWorkbenchContribution.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "commands/CommandsRegistry.h"
#include "commands/CommandService.h"
#include "platform/actions/common/MenuRegistry.h"
#include "InstantiationService.h"

#include <QString>

#include <functional>
#include <memory>
#include <vector>

// A0-M7h/M7p：六个 platform 服务在 plotscope 层（workbench 的兄弟命名空间），
// 前向声明必须在 workbench 之外，否则会误建成 workbench::workspace 等嵌套命名空间。
namespace nextpilot::plotscope {
namespace workspace {
class WorkspaceService;
}
namespace storage {
class StorageService;
} // namespace storage
namespace environment {
class EnvironmentService;
}
namespace notification {
class NotificationService;
}
namespace dialogs {
class HeadlessDialogService;
}
namespace telemetry {
class NoopTelemetryService;
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::workbench {

namespace settings {
class MinimalConfigurationService;
}

class ExtensionService;
class IExtensionService;
class IWorkbenchContributionsRegistry;
class Workbench;

class WorkbenchStarter
{
public:
    // 产品内置登记回调：startup 在标准内置之后、外部扩展之前调用；只拿组合根公开面。
    using BuiltinRegistrar = std::function<void(WorkbenchStarter &)>;

    explicit WorkbenchStarter(const nextpilot::plotscope::product::ProductConfiguration &spec = {},
                              const QString &settingsPath = QString(), const QString &extensionsDir = QString(),
                              BuiltinRegistrar builtinRegistrar = {});
    ~WorkbenchStarter();

    WorkbenchStarter(const WorkbenchStarter &) = delete;
    WorkbenchStarter &operator=(const WorkbenchStarter &) = delete;

    // startup 前登记外部扩展；startup 时交给 ExtensionService 按 activationEvents 激活。
    // 外部扩展禁止 core.* / app.* 命名空间；失败（空 id / 保留 id / 重复 id）返回 false。
    bool registerExtension(const ExtensionDescription &description, std::function<IWorkbenchContribution *()> factory);

    // 内置扩展专用入口：只有标准内置/产品内置清单调用，允许 core.* / app.* 命名空间。
    bool registerBuiltinExtension(const ExtensionDescription &description,
                                  std::function<IWorkbenchContribution *()> factory);

    // 启动组合根：建根容器 -> 注册壳服务 -> 建 Workbench -> build -> 生命周期阶段。
    // 只启动一次；重复调用为空操作。
    void startup();

    nextpilot::plotscope::instantiation::InstantiationService *services() { return &m_services; }
    IExtensionService *extensionService() const;
    IWorkbenchContributionsRegistry *contributions() { return &m_contributions; }
    ViewRegistry *viewRegistry() { return &m_viewsRegistry; }
    Workbench *workbench() { return m_workbench.get(); }
    const nextpilot::plotscope::product::ProductConfiguration &productConfiguration() const { return m_spec; }
    std::shared_ptr<settings::MinimalConfigurationService> minimalConfiguration() const
    {
        return m_minimalConfiguration;
    }

private:
    struct PendingExtension
    {
        ExtensionDescription description;
        std::function<IWorkbenchContribution *()> factory;
    };

    bool queueOrRegister(ExtensionDescription description, std::function<IWorkbenchContribution *()> factory,
                         bool builtin);

    const nextpilot::plotscope::product::ProductConfiguration m_spec;
    const QString m_settingsPath;
    const QString m_extensionsDir;
    const BuiltinRegistrar m_builtinRegistrar;

    nextpilot::plotscope::instantiation::InstantiationService m_services;
    nextpilot::plotscope::commands::CommandsRegistry m_commandsRegistry;
    nextpilot::plotscope::commands::CommandService m_commandService;
    MenuRegistry m_menuRegistry;
    ViewRegistry m_viewsRegistry;
    WorkbenchContributionsRegistry m_contributions;

    std::vector<PendingExtension> m_pendingExtensions;
    // 声明顺序决定析构顺序：Workbench 先声明、后析构，让扩展/贡献先于 Workbench 清理。
    std::unique_ptr<Workbench> m_workbench;
    std::unique_ptr<ExtensionService> m_extensionService;
    // 配置声明面与扩展生命周期同批回收；SettingsContribution 只借用同一实例。
    std::shared_ptr<settings::MinimalConfigurationService> m_minimalConfiguration;

    // A0-M7h/M7p：六个 platform 服务实例（组合根拥有，注册到容器的是借用裸指针）。
    std::unique_ptr<workspace::WorkspaceService> m_workspaceService;
    std::unique_ptr<environment::EnvironmentService> m_environmentService;
    std::unique_ptr<storage::StorageService> m_storageService;
    std::unique_ptr<notification::NotificationService> m_notificationService;
    std::unique_ptr<dialogs::HeadlessDialogService> m_dialogService;
    std::unique_ptr<telemetry::NoopTelemetryService> m_telemetryService;
};

} // namespace nextpilot::plotscope::workbench
