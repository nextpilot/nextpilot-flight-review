#include "FileExplorerContribution.h"

#include "FileExplorerView.h"
#include "TextEditorProvider.h"

#include "commands/ICommandService.h"
#include "IViewsService.h"
#include "WorkbenchServiceIds.h"
#include "workbench/common/views/ViewRegistry.h"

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

ExtensionDescription fileExplorerExtension()
{
    ExtensionDescription description;
    description.identifier = fileExplorerOwner();
    description.name = QStringLiteral("内置文件资源管理器");
    description.version = QStringLiteral("0.1.0");
    description.activationEvents << QStringLiteral("onStartupFinished");

    ContributesDoc doc;
    doc.owner = description.identifier;
    doc.viewContainers << activityContainer() << sidebarContainer();
    doc.views << fileView();
    doc.customEditors << textEditor();
    description.contributes = doc;
    return description;
}

FileExplorerContribution::FileExplorerContribution(QString workspaceFolder)
    : m_workspaceFolder(std::move(workspaceFolder))
{
}

FileExplorerContribution::~FileExplorerContribution() { dispose(); }

void FileExplorerContribution::initialize(nextpilot::plotscope::instantiation::InstantiationService &services)
{
    auto *views = services.accessor().get(kViewsReadbackId);
    m_registry = services.accessor().get(kViewRegistryServiceId);
    if (!views || !m_registry)
    {
        qWarning() << "files: 视图服务未就绪，File Explorer 不注册";
        return;
    }

    const QString owner = fileExplorerOwner();
    const bool viewRegistered = views->registerViewProvider(
        fileExplorerViewId(),
        [root = m_workspaceFolder](Workbench &workbench, ICommandService &, QWidget *parent) {
            return new FileExplorerView(workbench, root, parent);
        },
        owner);
    if (!viewRegistered)
        qWarning() << "files: File Explorer view provider 注册失败";

    m_textProvider = std::make_unique<TextEditorProvider>();
    m_textRegistration = m_registry->registerEditorProvider(textEditorViewType(), m_textProvider.get(), owner);
    if (!m_textRegistration)
        qWarning() << "files: 文本编辑器 provider 注册失败";
}

void FileExplorerContribution::dispose()
{
    m_textRegistration.reset();
    m_textProvider.reset();
    if (m_registry)
        m_registry->unregisterOwner(fileExplorerOwner());
    m_registry = nullptr;
}

} // namespace nextpilot::plotscope::workbench::files
