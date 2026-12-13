#include "explorerFileContrib.h"

#include "explorerViewlet.h"

#include "platform/commands/common/commands.h"
#include "workbench/common/contributions.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/workspace/common/workspace.h"

#include <QDebug>
#include <QWidget>
#include <memory>

namespace nextpilot::plotscope::workbench::files {

using nextpilot::plotscope::commands::ICommandService;

namespace {

constexpr const char *kOwner = "core.workbench.files";

IViewContainer activityContainer()
{
    IViewContainer activity;
    activity.id = fileExplorerActivityId();
    activity.title = QStringLiteral("资源管理器");
    activity.area = QStringLiteral("activitybar");
    activity.icon = QStringLiteral("file_open");
    activity.order = 0;
    activity.panelTypes << fileExplorerViewId();
    return activity;
}

IViewContainer sidebarContainer()
{
    IViewContainer sidebar;
    sidebar.id = fileExplorerContainerId();
    sidebar.title = QStringLiteral("资源管理器");
    sidebar.area = QStringLiteral("sidebar");
    sidebar.icon = QStringLiteral("file_open");
    sidebar.order = 0;
    return sidebar;
}

IView fileView()
{
    IView view;
    view.id = fileExplorerViewId();
    view.name = QStringLiteral("资源管理器");
    view.container = fileExplorerContainerId();
    view.icon = QStringLiteral("file_open");
    view.order = 0;
    return view;
}

} // namespace

QString fileExplorerViewId() { return QStringLiteral("workbench.explorer.fileView"); }
QString fileExplorerActivityId() { return QStringLiteral("workbench.view.explorer"); }
QString fileExplorerContainerId() { return QStringLiteral("workbench.explorer"); }
QString fileExplorerOwner() { return QString::fromLatin1(kOwner); }

IExtensionContributions fileExplorerContributes()
{
    IExtensionContributions doc;
    doc.owner = fileExplorerOwner();
    doc.viewContainers << activityContainer() << sidebarContainer();
    doc.views << fileView();
    // 声明面只留 views：文件由 Scintilla（priority=Default, scheme=file）唯一承载，
    // 内置文本编辑器已退役，不再有 builtin 兜底编辑器参与候选。
    return doc;
}

namespace {

// 对位基准 files.contribution.ts:108 的 `registerWorkbenchContribution2(ExplorerViewletViewsContribution.ID, ExplorerViewletViewsContribution, BlockStartup)`：
// 进程级注册一次；workspaceFolder 从容器里的 workspace 服务取，不在这里塞外部参数。
struct FileExplorerContributionRegistration
{
    FileExplorerContributionRegistration()
    {
        registerWorkbenchContribution2(
            fileExplorerOwner(),
            [](const nextpilot::plotscope::instantiation::ServicesAccessor &a) {
                return std::make_unique<ExplorerViewletViewsContribution>(a).release();
            },
            WorkbenchPhase::BlockStartup);
    }
};
const FileExplorerContributionRegistration g_fileExplorerContributionRegistration;

} // namespace

ExplorerViewletViewsContribution::ExplorerViewletViewsContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    // 对位 VSCode ExplorerViewletViewsContribution：ctor 经 ServicesAccessor 取依赖并
    // 完成装配（原 initialize 逻辑并入构造）。声明面（views/customEditors）与运行层
    // provider 由 contribution 自包含地挂进各注册表。这些表在组合根早期就绪，早于
    // build——因此 contribution 走 BlockStartup(Starting) 阶段即可。
    m_declarations = &viewsRegistry();
    m_providers = accessor.get(Extensions::ViewProviderService);
    m_editorResolver = accessor.get(Extensions::EditorResolverService);
    if (!m_declarations || !m_providers || !m_editorResolver)
    {
        qWarning() << "files: 视图注册表未就绪，File Explorer 不注册";
        return;
    }

    // 工作区根从 IWorkspaceContextService 取——与 workspace 服务共享同一份事实。
    QString root;
    if (auto *workspace = accessor.get(Extensions::WorkspaceService))
    {
        const QStringList folders = workspace->workspaceFolders();
        if (!folders.isEmpty())
            root = folders.first();
    }
    const QString owner = fileExplorerOwner();
    // 声明先于 provider：registerEditor 要求 viewType 已声明。
    // 两块先各自 validate 再写（整份登记或整份拒绝），失败即早退，不留半挂载。
    const IExtensionContributions doc = fileExplorerContributes();
    if (!m_declarations->validate(doc, owner) || !m_editorResolver->validate(doc, owner))
    {
        m_declarations = nullptr;
        m_providers = nullptr;
        m_editorResolver = nullptr;
        qWarning() << "files: 视图声明未登记（全局 id 冲突），File Explorer 不注册";
        return;
    }
    m_declarations->declare(doc, owner);
    m_editorResolver->declare(doc, owner);

    m_viewRegistration = m_providers->registerProvider(
        fileExplorerViewId(),
        [root](Workbench &workbench, ICommandService &, QWidget *parent) {
            return new ExplorerViewPaneContainer(workbench, root, parent);
        },
        owner);
    if (!m_viewRegistration)
    {
        rollback(owner);
        qWarning() << "files: File Explorer view provider 注册失败，已回滚声明";
        return;
    }

    // 本贡献只负责资源管理器视图：内置文本编辑器已退役，文件由 Scintilla
    // （priority=Default, scheme=file）唯一承载，装配期不再有"让位"裁决。
}

void ExplorerViewletViewsContribution::rollback(const QString &owner)
{
    if (m_declarations)
        m_declarations->undeclare(owner);
    if (m_editorResolver)
        m_editorResolver->undeclare(owner);
    if (m_providers)
        m_providers->unregisterOwner(owner);
    m_declarations = nullptr;
    m_providers = nullptr;
    m_editorResolver = nullptr;
}

void ExplorerViewletViewsContribution::dispose()
{
    // 对位基准 register 返回的 IDisposable：显式 dispose() 触发撤销 lambda 再 reset()。
    if (m_viewRegistration)
        m_viewRegistration->dispose();
    m_viewRegistration.reset();
    rollback(fileExplorerOwner());
}

} // namespace nextpilot::plotscope::workbench::files
