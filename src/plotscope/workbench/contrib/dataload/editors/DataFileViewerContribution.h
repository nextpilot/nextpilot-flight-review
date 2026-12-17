#pragma once

// 数据文件查看器的 Workbench Contribution：按文件名后缀声明 customEditor 并注册 provider。
// owner 与 contribution id 一致，重复 id 由注册表拒绝。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <memory>

namespace nextpilot::plotscope::workbench {
class EditorResolverService;
}

namespace nextpilot::plotscope::data {

class DataFileViewerProvider;

class DataFileViewerContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                         public nextpilot::plotscope::base::IDisposable
{
public:
    explicit DataFileViewerContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~DataFileViewerContribution() override;

    void dispose() override;

private:
    nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    std::unique_ptr<DataFileViewerProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
    bool m_registered = false; // dispose 幂等：显式 dispose 后析构不重复撤销
};

} // namespace nextpilot::plotscope::data