#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::commands {
class ICommandService;
}
namespace nextpilot::plotscope::workbench {
class IEditorProvider;
class IWorkbenchContributionsRegistry;
class ViewRegistry;
}
namespace nextpilot::plotscope::workbench::settings {
class MinimalConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

// 设置贡献的视图声明面：customEditor。命令元数据在 initialize 里与 handler 一起登记。
// 对位 VSCode `settings.contribution.ts` 的 `registerWorkbenchContribution2` 自包含声明。
ContributesDoc settingsContributes();

// 把 Settings 作为 workbench contribution 登记到 Starting 阶段；重复 id 返回 false。
bool registerSettingsContribution(IWorkbenchContributionsRegistry &contributions,
                                  std::shared_ptr<MinimalConfigurationService> configuration);

// 工作台内置 Settings 贡献：声明、provider 与 openSettings 命令都由 initialize 自包含。
// 对应 VSCode `workbench/contrib/settings/browser/settings.contribution.ts`。
class SettingsContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    explicit SettingsContribution(std::shared_ptr<MinimalConfigurationService> configuration);
    ~SettingsContribution() override;

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    std::shared_ptr<MinimalConfigurationService> m_configuration;
    nextpilot::plotscope::workbench::ViewRegistry *m_registry = nullptr;
    nextpilot::plotscope::commands::ICommandService *m_commands = nullptr;
    std::unique_ptr<nextpilot::plotscope::workbench::IEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_providerRegistration;
    bool m_commandRegistered = false;
};

} // namespace nextpilot::plotscope::workbench::settings
