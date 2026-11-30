#include "WorkbenchContributionsRegistry.h"

#include <QDebug>
#include <QString>

namespace nextpilot::plotscope::workbench {

WorkbenchContributionsRegistry::~WorkbenchContributionsRegistry() { disposeAll(); }

void WorkbenchContributionsRegistry::disposeAll()
{
    // 贡献实例归注册表，先 dispose 再析构，顺序与激活相反。
    for (auto it = m_instances.rbegin(); it != m_instances.rend(); ++it)
        if (*it)
        {
            try
            {
                (*it)->dispose();
            }
            catch (...)
            {
                qWarning() << "[WorkbenchContributionsRegistry] dispose threw";
            }
        }
    m_instances.clear();
}

void WorkbenchContributionsRegistry::registerWorkbenchContribution(
    const nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution> &descriptor, LifecyclePhase phase)
{
    Entry entry;
    entry.descriptor =
        std::make_shared<nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution>>(descriptor);
    entry.phase = phase;
    m_entries.push_back(std::move(entry));
}

void WorkbenchContributionsRegistry::instantiate(nextpilot::plotscope::instantiation::InstantiationService &services,
                                                 LifecyclePhase phase)
{
    // 只处理登记阶段等于当前阶段的条目；每个条目只实例化一次。
    // 按索引遍历：贡献在 initialize 里追加登记时 vector 可能扩容，引用会失效。
    for (std::size_t i = 0; i < m_entries.size(); ++i)
    {
        if (m_entries[i].instantiated || m_entries[i].phase != phase)
            continue;

        auto descriptor = m_entries[i].descriptor;
        m_entries[i].instantiated = true;
        void *raw = descriptor ? descriptor->createRaw() : nullptr;
        auto *contribution = static_cast<IWorkbenchContribution *>(raw);
        if (!contribution)
        {
            m_diagnostics.append(
                QStringLiteral("contribution factory returned null (phase=%1)").arg(static_cast<int>(phase)));
            continue;
        }

        // createRaw 返回裸指针：先交给 unique_ptr 接管，initialize 抛异常时也不会泄漏。
        std::unique_ptr<IWorkbenchContribution> instance(contribution);
        try
        {
            instance->initialize(services);
        }
        catch (...)
        {
            m_diagnostics.append(
                QStringLiteral("contribution initialize threw (phase=%1)").arg(static_cast<int>(phase)));
            continue;
        }
        m_instances.emplace_back(std::move(instance));
    }
}

} // namespace nextpilot::plotscope::workbench
