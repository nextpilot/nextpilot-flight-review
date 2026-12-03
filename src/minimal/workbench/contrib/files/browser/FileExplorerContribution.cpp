#include "FileExplorerContribution.h"

#include "FileExplorerView.h"
#include "TextEditorProvider.h"

#include "platform/commands/common/ICommandService.h"
#include "WorkbenchServiceIds.h"
#include "workbench/common/contributions/IWorkbenchContributionsRegistry.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/common/contributions/LifecyclePhase.h"
#include "workbench/common/views/ViewRegistry.h"
#include "InstantiationService.h"
#include "workspace/IWorkspaceContextService.h"

#include <QDebug>
#include <QWidget>

namespace nextpilot::plotscope::workbench::files {

using nextpilot::plotscope::commands::ICommandService;

namespace {

constexpr const char *kOwner = "core.workbench.files";

ContributedViewContainer activityContainer()
{
    ContributedViewContainer activity;
    activity.id = fileExplorerActivityId();
    activity.title = QStringLiteral("资源管理器");
    activity.area = QStringLiteral("activitybar");
    activity.icon = QStringLiteral("file_open");
    activity.order = 0;
    activity.panelTypes << fileExplorerViewId();
    return activity;
}

ContributedViewContainer sidebarContainer()
{
    ContributedViewContainer sidebar;
    sidebar.id = fileExplorerContainerId();
    sidebar.title = QStringLiteral("资源管理器");
    sidebar.area = QStringLiteral("sidebar");
    sidebar.icon = QStringLiteral("file_open");
    sidebar.order = 0;
    return sidebar;
}

ContributedView fileView()
{
    ContributedView view;
    view.id = fileExplorerViewId();
    view.name = QStringLiteral("资源管理器");
    view.container = fileExplorerContainerId();
    view.icon = QStringLiteral("file_open");
    view.order = 0;
    return view;
}

ContributedCustomEditor textEditor()
{
    ContributedCustomEditor editor;
    editor.viewType = textEditorViewType();
    editor.displayName = QStringLiteral("文本编辑器");
    ContributedEditorSelector selector;
    selector.mime = QStringLiteral("text/plain");
    editor.selector << selector;
    editor.priority = 0;
    return editor;
}

} // namespace

QString fileExplorerViewId() { return QStringLiteral("workbench.explorer.fileView"); }
QString fileExplorerActivityId() { return QStringLiteral("workbench.view.explorer"); }
QString fileExplorerContainerId() { return QStringLiteral("workbench.explorer"); }
QString textEditorViewType() { return QStringLiteral("workbench.editor.text"); }
QString fileExplorerOwner() { return QString::fromLatin1(kOwner); }

ContributesDoc fileExplorerContributes()
{
    ContributesDoc doc;
    doc.owner = fileExplorerOwner();
    doc.viewContainers << activityContainer() << sidebarContainer();
    doc.views << fileView();
    doc.customEditors << textEditor();
    return doc;
}

namespace {

// 对位基准模块顶层的 `registerWorkbenchContribution2('workbench.contrib.fileExplorer', FileExplorerContribution, BlockStartup)`：
// 进程级注册一次；workspaceFolder 从容器里的 workspace 服务取，不在这里塞外部参数。
struct FileExplorerContributionRegistration
{
    FileExplorerContributionRegistration()
    {
        registerWorkbenchContribution2(fileExplorerOwner(),
                                       nextpilot::plotscope::instantiation::SyncDescriptor<IWorkbenchContribution>(
                                           [](const nextpilot::plotscope::instantiation::ServicesAccessor &a) {
                                               const auto *workspace = a.get(kWorkspaceServiceId);
                                               return new FileExplorerContribution(
                                                   workspace ? workspace->workspaceFolders().value(0) : QString());
                                           }),
                                       LifecyclePhase::Starting);
    }
};
const FileExplorerContributionRegistration g_fileExplorerContributionRegistration;

} // namespace

FileExplorerContribution::FileExplorerContribution(QString workspaceFolder)
    : m_workspaceFolder(std::move(workspaceFolder))
{
}

FileExplorerContribution::~FileExplorerContribution() { dispose(); }

void FileExplorerContribution::initialize(nextpilot::plotscope::instantiation::InstantiationService &services)
{
    // 对位 VSCode ExplorerViewletViewsContribution：声明面（views/customEditors）与运行层
    // provider 由 contribution 自包含地挂进 views.registry。该表在组合根早期就绪，早于
    // build——因此 contribution 走 BlockStartup(Starting) 阶段即可，稳定早于默认面板 openView。
    m_theme = services.accessor().get(kThemeServiceId);
    m_registry = services.accessor().get(kViewRegistryServiceId);
    if (!m_registry)
    {
        qWarning() << "files: views.registry 未就绪，File Explorer 不注册";
        return;
    }

    // 工作区根从 IWorkspaceContextService 取——与 workspace 服务共享同一份事实，
    // 避免入口构造参数与服务各持一份产生分歧；无服务时回退到构造参数。
    QString root = m_workspaceFolder;
    if (auto *workspace = services.accessor().get(kWorkspaceServiceId))
    {
        const QStringList folders = workspace->workspaceFolders();
        if (!folders.isEmpty())
            root = folders.first();
    }
    const QString owner = fileExplorerOwner();
    // 声明先于 provider：registerEditorProvider 要求 viewType 已声明。
    // declare 失败（全局 id 冲突）即早退，避免 provider 已注册但声明缺失的不一致状态。
    if (!m_registry->declare(fileExplorerContributes(), owner))
    {
        m_registry = nullptr;
        qWarning() << "files: 视图声明未登记（全局 id 冲突），File Explorer 不注册";
        return;
    }

    const bool viewRegistered = m_registry->registerViewProvider(
        fileExplorerViewId(),
        [root](Workbench &workbench, ICommandService &, QWidget *parent) {
            return new FileExplorerView(workbench, root, parent);
        },
        owner);
    if (!viewRegistered)
    {
        m_registry->undeclare(owner);
        m_registry = nullptr;
        qWarning() << "files: File Explorer view provider 注册失败，已回滚声明";
        return;
    }

    m_textProvider = std::make_unique<TextEditorProvider>(m_theme);
    m_textRegistration = m_registry->registerEditorProvider(textEditorViewType(), m_textProvider.get(), owner);
    if (!m_textRegistration)
    {
        m_textProvider.reset();
        m_registry->undeclare(owner);
        m_registry = nullptr;
        qWarning() << "files: 文本编辑器 provider 注册失败，已回滚声明";
    }
}

void FileExplorerContribution::dispose()
{
    m_textRegistration.reset();
    m_textProvider.reset();
    // undeclare 已内含 unregisterOwner；再调一次会把 provider 清理写两遍。
    if (m_registry)
        m_registry->undeclare(fileExplorerOwner());
    m_registry = nullptr;
}

} // namespace nextpilot::plotscope::workbench::files
