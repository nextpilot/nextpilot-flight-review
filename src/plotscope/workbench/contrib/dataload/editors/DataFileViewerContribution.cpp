#include "DataFileViewerContribution.h"

#include "DataFileViewerProvider.h"
#include "ParserCatalog.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "workbench/services/editor/browser/editorResolverService.h"

#include <QDebug>

#include <memory>

namespace nextpilot::plotscope::data {

namespace {
constexpr const char *kOwner = "core.dataFileViewer";
constexpr const char *kViewType = "workbench.editor.dataFileViewer";
} // namespace

DataFileViewerContribution::DataFileViewerContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_registry = accessor.get(workbench::Extensions::EditorResolverService);
    if (!m_registry)
        return;

    workbench::IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QStringLiteral("数据文件");
    editor.owner = QString::fromLatin1(kOwner);
    // 候选后缀从格式声明索引取，不写死：索引的唯一来源是 DatatypesRegistry
    // （manifest contributes.datatypes + 内置解析器投影），ParserCatalog 是它在机制库侧的
    // 只读视图。工具箱把某个解析器链进产品后，候选后缀自动跟着出现，无需改本文件。
    // 构造期取一次即可：selector 是注册期快照（对位 contributes.customEditors.selector），
    // 不随索引后续增删变化。
    const QStringList patterns = context::ParserCatalog::patterns();
    if (patterns.isEmpty())
    {
        // 声明面必须与真实能力一致：没有任何可用解析器时不注册这个查看器，
        // 免得不带 selector 的空声明混进 Reopen Editor With... 候选项。
        qWarning() << "[DataFileViewerContribution] 格式声明索引为空，跳过注册";
        return;
    }
    for (const QString &pattern : patterns)
    {
        workbench::ContributedEditorSelector selector;
        selector.filenamePattern = pattern;
        editor.selector.append(selector);
    }
    // 对位 contributes.customEditors.priority = "option"：
    // 默认仍由文本编辑器打开 csv，用户经 `Reopen Editor With...` 选中本查看器
    // （选择写进 workbench.editorAssociations）后才由它接管。
    editor.priority = workbench::EditorPriority::Option;

    m_provider = std::make_unique<DataFileViewerProvider>();
    m_registration = m_registry->registerEditor(editor, m_provider.get());
    if (!m_registration)
    {
        m_provider.reset();
        m_registry = nullptr;
        qWarning() << "[DataFileViewerContribution] customEditor 注册失败，跳过";
        return;
    }
    m_registered = true;
}

DataFileViewerContribution::~DataFileViewerContribution() { dispose(); }

void DataFileViewerContribution::dispose()
{
    if (!m_registered)
        return;
    m_registered = false;
    // IDisposable 析构不触发撤销 lambda：显式 dispose() 再 reset()，精确撤销声明 + provider。
    if (m_registration)
        m_registration->dispose();
    m_registration.reset();
    m_provider.reset();
    m_registry = nullptr;
}

} // namespace nextpilot::plotscope::data

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
struct DataFileViewerContributionRegistrar
{
    DataFileViewerContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataFileViewer"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<data::DataFileViewerContribution>(a).release();
            },
            workbench::WorkbenchPhase::AfterRestored);
    }
};
[[maybe_unused]] const DataFileViewerContributionRegistrar g_dataFileViewerContributionRegistered;

} // namespace