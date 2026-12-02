#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::workbench {
class ViewRegistry;
}
namespace nextpilot::plotscope::script {
class LuaEditorProvider;
}

namespace nextpilot::plotscope::script {

class ScriptingContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    ScriptingContribution();
    ~ScriptingContribution() override;

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    nextpilot::plotscope::workbench::ViewRegistry *m_registry = nullptr;
    std::unique_ptr<LuaEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
};

} // namespace nextpilot::plotscope::script
