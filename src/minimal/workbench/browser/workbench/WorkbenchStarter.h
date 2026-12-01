#pragma once

// minimal 的组合根：对位 VSCode `workbench.web.main.ts` / `workbench.desktop.main.ts`。
//
// 职责边界：
//   - 创建根 `InstantiationService`，登记全部 workbench 服务；
//   - 创建贡献注册表 / 扩展运行时 / 命令层 / 菜单表；
//   - 最后创建 `Workbench` 并驱动 build 与生命周期阶段。
//
// `Workbench` 只做工作台本体（部件/布局），不再自己建服务。产品入口只给
// `ProductConfiguration` 和扩展清单，不持有服务容器。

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
    explicit WorkbenchStarter(const nextpilot::plotscope::product::ProductConfiguration &spec = {},
                              const QString &settingsPath = QString());
    ~WorkbenchStarter();

    WorkbenchStarter(const WorkbenchStarter &) = delete;
    WorkbenchStarter &operator=(const WorkbenchStarter &) = delete;

    // startup 前登记内置扩展；startup 时交给 ExtensionService 按 activationEvents 激活。
    // 失败（空 id / 空工厂 / 重复 id）返回 false，并写 qWarning。
    bool registerExtension(const ExtensionDescription &description, std::function<IWorkbenchContribution *()> factory);

    // 启动组合根：建根容器 -> 注册壳服务 -> 建 Workbench -> build -> 生命周期阶段。
    // 只启动一次；重复调用为空操作。
    void startup();

    nextpilot::plotscope::instantiation::InstantiationService *services() { return &m_services; }
    IExtensionService *extensionService() const;
    IWorkbenchContributionsRegistry *contributions() { return &m_contributions; }
    ViewRegistry *viewRegistry() { return &m_viewsRegistry; }
    Workbench *workbench() { return m_workbench.get(); }

private:
    struct PendingExtension
    {
        ExtensionDescription description;
        std::function<IWorkbenchContribution *()> factory;
    };

    const nextpilot::plotscope::product::ProductConfiguration m_spec;
    const QString m_settingsPath;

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
};

} // namespace nextpilot::plotscope::workbench
