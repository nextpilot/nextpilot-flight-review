#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::workbench {
class IEditorProvider;
}
namespace nextpilot::plotscope::workbench::settings {
class MinimalConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

// 工作台内置 Settings 贡献：注册 provider 与 openSettings 命令；customEditor 声明
// 由 `core.settings` 内置扩展的 contributes 经 ExtensionService 统一挂载。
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
    std::unique_ptr<nextpilot::plotscope::workbench::IEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_providerRegistration;
};

} // namespace nextpilot::plotscope::workbench::settings
