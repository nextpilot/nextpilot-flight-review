#pragma once

#include "LifecyclePhase.h"
#include "IWorkbenchContribution.h"
#include "InstantiationService.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `IWorkbenchContributionsRegistry`：按阶段登记/实例化同进程贡献。
class IWorkbenchContributionsRegistry
{
public:
    virtual ~IWorkbenchContributionsRegistry() = default;

    // 对位 VSCode `registerWorkbenchContribution2(id, ctor, phase)`：id 是贡献的稳定身份，
    // 重复 id 拒绝登记并返回 false；诊断按 id 定位，不靠 phase 猜。
    virtual bool registerWorkbenchContribution(
        const QString &id,
        const nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution> &descriptor,
        LifecyclePhase phase) = 0;

    virtual void instantiate(nextpilot::plotscope::instantiation::InstantiationService &services,
                             LifecyclePhase phase) = 0;
};

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry>
{
    static QString value() { return QStringLiteral("workbench.contributions"); }
};
} // namespace nextpilot::plotscope::instantiation

namespace nextpilot::plotscope::workbench {
// 服务 id：产品/组合根在 startup 前把贡献登记进父容器；工作台从子容器按名取用。
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IWorkbenchContributionsRegistry>
    kWorkbenchContributionsRegistryId{"workbench.contributions"};
} // namespace nextpilot::plotscope::workbench
