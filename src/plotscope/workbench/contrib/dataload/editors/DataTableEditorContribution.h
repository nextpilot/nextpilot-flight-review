#pragma once

// 数据表格页作为 Workbench Contribution：声明 customEditor 并注册 provider。
// owner 与 contribution id 一致，重复 id 由注册表拒绝。对位 PlotEditorContribution。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <memory>

namespace nextpilot::plotscope {
namespace workbench {
class EditorResolverService;
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::data {

class DataTableEditorProvider;

class DataTableEditorContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                          public nextpilot::plotscope::base::IDisposable
{
public:
    explicit DataTableEditorContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~DataTableEditorContribution() override;

    void dispose() override;

private:
    nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    std::unique_ptr<DataTableEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
    bool m_registered = false; // dispose 幂等：显式 dispose 后析构不重复 undeclare
};

} // namespace nextpilot::plotscope::data
