#pragma once

#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::commands {
class ICommandService;
}
namespace nextpilot::plotscope::workbench {
class IStatusbarService;
}

namespace nextpilot::plotscope::contrib::examples {

class HelloExtension final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                             public nextpilot::plotscope::base::IDisposable
{
public:
    static nextpilot::plotscope::workbench::IExtensionDescription description();
    // 对位基准：扩展工厂拿 ServicesAccessor 在构造期注入依赖。
    static nextpilot::plotscope::workbench::IWorkbenchContribution *
    create(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);

    explicit HelloExtension(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    // IDisposable：反激活时撤销命令。
    void dispose() override;

private:
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_commandRegistration;
};

} // namespace nextpilot::plotscope::contrib::examples
