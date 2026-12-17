#pragma once

#include "base/common/lifecycle.h"
#include "workbench/common/contributions.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>

namespace nextpilot::plotscope::workbench {
class EditorResolverService;
}
namespace nextpilot::plotscope::protocol {
class ProtocolEditorProvider;
}

namespace nextpilot::plotscope::protocol {

// 协议页作为普通 Workbench Contribution 接入：声明 customEditor 并注册 provider。
// owner 与 contribution id 一致，重复 id 由注册表拒绝。
class ProtocolEditorContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                         public nextpilot::plotscope::base::IDisposable
{
public:
    explicit ProtocolEditorContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~ProtocolEditorContribution() override = default;

    void dispose() override;

private:
    nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    std::unique_ptr<ProtocolEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
};

} // namespace nextpilot::plotscope::protocol
