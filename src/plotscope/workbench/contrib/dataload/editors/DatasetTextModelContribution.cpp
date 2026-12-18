#include "DatasetTextModelContribution.h"

#include "DataEngineService.h"
#include "DatasetTextModelProvider.h"
#include "editor/common/services/resolverService.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts

#include <QDebug>

#include <memory>

namespace nextpilot::plotscope::contrib::data {

DatasetTextModelContribution::DatasetTextModelContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    auto *resolver = accessor.get(editor::kTextModelService);
    auto *datasetService = accessor.get(nextpilot::plotscope::dataengine::kDataEngineServiceId);
    if (!resolver || !datasetService)
    {
        qWarning() << "[DatasetTextModelContribution] ITextModelService 或 IDataEngineService 缺失，跳过注册";
        return;
    }

    m_provider = std::make_unique<dataset::DatasetTextModelContentProvider>(datasetService);
    // scheme 清单由 dataset 领域导出（与 URI 解析、provider 分支同一份真相），此处不写字面量。
    for (const QString &scheme : dataset::datasetTextModelSchemes())
        m_registrations.push_back(resolver->registerTextModelContentProvider(scheme, m_provider.get()));
}

DatasetTextModelContribution::~DatasetTextModelContribution() { dispose(); }

void DatasetTextModelContribution::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    // IDisposable 析构不触发撤销 lambda：显式 dispose() 后清表，精确撤销四个 scheme。
    for (auto &registration : m_registrations)
        if (registration)
            registration->dispose();
    m_registrations.clear();
    m_provider.reset();
}

} // namespace nextpilot::plotscope::contrib::data

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
struct DatasetTextModelContributionRegistrar
{
    DatasetTextModelContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataset"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::data::DatasetTextModelContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const DatasetTextModelContributionRegistrar g_datasetTextModelContributionRegistered;

} // namespace
