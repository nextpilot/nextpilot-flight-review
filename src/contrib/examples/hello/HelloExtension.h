#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"

namespace nextpilot::plotscope::commands {
class ICommandService;
}
namespace nextpilot::plotscope::workbench {
class IStatusbarService;
}

namespace nextpilot::plotscope::contrib::examples {

class HelloExtension final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    static nextpilot::plotscope::workbench::ExtensionDescription description();
    static nextpilot::plotscope::workbench::IWorkbenchContribution *create();

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    nextpilot::plotscope::commands::ICommandService *m_commands = nullptr;
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
};

} // namespace nextpilot::plotscope::contrib::examples
