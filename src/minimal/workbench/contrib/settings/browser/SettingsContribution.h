#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::workbench {
class IEditorProvider;
class IConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

// 工作台内置 Settings 贡献：声明 customEditor、注册 provider 与 openSettings 命令。
// 对应 VSCode `workbench/contrib/settings/browser/settings.contribution.ts`。
class SettingsContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    SettingsContribution();
    ~SettingsContribution() override;

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    std::shared_ptr<nextpilot::plotscope::workbench::IConfigurationService> m_configuration;
    std::unique_ptr<nextpilot::plotscope::workbench::IEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_providerRegistration;
};

} // namespace nextpilot::plotscope::workbench::settings
