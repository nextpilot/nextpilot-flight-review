#include "DataTableEditorContribution.h"

#include "DataTableEditorProvider.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "workbench/services/editor/browser/editorResolverService.h"

#include <QDebug>

#include <memory>

namespace nextpilot::plotscope::data {

namespace {
constexpr const char *kOwner = "core.dataTable";
constexpr const char *kViewType = "workbench.editor.dataTable";
constexpr const char *kMime = "application/x-dataset-table";
} // namespace

DataTableEditorContribution::DataTableEditorContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_registry = accessor.get(workbench::Extensions::EditorResolverService);
    if (!m_registry)
        return;

    // 一次 registerEditor 完成 selector 声明 + provider 注册，返回 IDisposable 精确撤销。
    workbench::IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QStringLiteral("数据表格");
    editor.owner = QString::fromLatin1(kOwner);
    workbench::ContributedEditorSelector selector;
    selector.mime = QString::fromLatin1(kMime);
    editor.selector.append(selector);
    editor.priority = workbench::EditorPriority::Default;

    m_provider = std::make_unique<DataTableEditorProvider>(accessor);
    m_registration = m_registry->registerEditor(editor, m_provider.get());
    if (!m_registration)
    {
        m_provider.reset();
        m_registry = nullptr;
        qWarning() << "[DataTableEditorContribution] customEditor 注册失败，跳过";
        return;
    }
    m_registered = true;
}

DataTableEditorContribution::~DataTableEditorContribution() { dispose(); }

void DataTableEditorContribution::dispose()
{
    if (m_registered)
    {
        m_registered = false;
        // IDisposable 析构不触发撤销 lambda：显式 dispose() 再 reset()，精确撤销声明 + provider。
        if (m_registration)
            m_registration->dispose();
        m_registration.reset();
        m_provider.reset();
        m_registry = nullptr;
    }
}

} // namespace nextpilot::plotscope::data

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
struct DataTableEditorContributionRegistrar
{
    DataTableEditorContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataTable"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<data::DataTableEditorContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const DataTableEditorContributionRegistrar g_dataTableEditorContributionRegistered;

} // namespace
