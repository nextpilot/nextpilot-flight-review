#pragma once

#include "IWorkbenchContributionsRegistry.h"

#include <QStringList>

#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `registerWorkbenchContribution2(id, ctor, phase)`：进程级登记面，
// 各 Workbench 组合根 的注册表在构造时复制这份清单。贡献实现随宿主编译/链接，
// 不需要产品入口逐个 include 或传回调。
void registerWorkbenchContribution2(
    const QString &id, const nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution> &descriptor,
    LifecyclePhase phase);

class WorkbenchContributionsRegistry final : public IWorkbenchContributionsRegistry
{
public:
    WorkbenchContributionsRegistry();
    ~WorkbenchContributionsRegistry() override;

    bool registerWorkbenchContribution(
        const QString &id,
        const nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution> &descriptor,
        LifecyclePhase phase) override;
    void instantiate(nextpilot::plotscope::instantiation::InstantiationService &services,
                     LifecyclePhase phase) override;

    // 按实例化逆序 dispose，并清空实例表；供组合根在 Workbench 销毁前显式调用。
    void disposeAll();

    int instantiatedCount() const { return static_cast<int>(m_instances.size()); }
    QStringList diagnostics() const { return m_diagnostics; }

private:
    struct Entry
    {
        QString id;
        std::shared_ptr<const nextpilot::plotscope::instantiation::IDescriptor> descriptor;
        LifecyclePhase phase = LifecyclePhase::Starting;
        bool instantiated = false;
    };

    std::vector<Entry> m_entries;
    std::vector<std::unique_ptr<IWorkbenchContribution>> m_instances;
    QStringList m_diagnostics;
};

// 对位 VSCode `export const WorkbenchContributionsRegistry`：模块级单例，不是服务。
// 对位基准 `WorkbenchContributionsRegistry.INSTANCE`（进程级单例）。
WorkbenchContributionsRegistry &workbenchContributionsRegistry();

} // namespace nextpilot::plotscope::workbench
