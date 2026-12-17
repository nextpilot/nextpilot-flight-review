#include "workbench/services/configuration/browser/configurationService.h"

#include <QDir>

namespace nextpilot::plotscope::workspace {

namespace {
QStringList normalizeFolders(const QStringList &folders)
{
    QStringList normalized;
    normalized.reserve(folders.size());
    for (const QString &raw : folders)
    {
        const QString path = QDir::cleanPath(raw);
        if (path.isEmpty() || normalized.contains(path))
            continue;
        normalized.append(path);
    }
    return normalized;
}

// 对位基准 workspace.ts:307 IWorkspaceFolderData：uri=路径、name=basename、index=序号。
IWorkspaceFolder toFolder(const QString &path, int index)
{
    IWorkspaceFolder folder;
    folder.uri = path;
    folder.name = QDir(path).dirName();
    if (folder.name.isEmpty())
        folder.name = path;
    folder.index = index;
    return folder;
}

QList<IWorkspaceFolder> toFolders(const QStringList &paths)
{
    QList<IWorkspaceFolder> folders;
    folders.reserve(paths.size());
    for (int i = 0; i < paths.size(); ++i)
        folders.append(toFolder(paths.at(i), i));
    return folders;
}

// 对位基准 getWorkspaceFolder(resource)：resource 落在某 folder 之内即命中该 folder；
// 多根命中取最长前缀（最具体的根），与基准 TernarySearchTree.findSubstr 语义一致。
QString longestContainingFolder(const QStringList &folders, const QString &resource)
{
    const QString clean = QDir::cleanPath(resource);
    QString best;
    for (const QString &folder : folders)
    {
        if (clean == folder || clean.startsWith(folder + QLatin1Char('/')))
        {
            if (folder.size() > best.size())
                best = folder;
        }
    }
    return best;
}
} // namespace

WorkspaceService::WorkspaceService(const QStringList &folders, QObject *parent)
    : QObject(parent), m_folders(normalizeFolders(folders))
{
}

foundation::Event<WorkbenchState> WorkspaceService::onDidChangeWorkbenchState() const
{
    return m_onDidChangeWorkbenchState.event();
}
foundation::Event<void> WorkspaceService::onDidChangeWorkspaceName() const
{
    return m_onDidChangeWorkspaceName.event();
}
foundation::Event<IWorkspaceFoldersChangeEvent> WorkspaceService::onDidChangeWorkspaceFolders() const
{
    return m_onDidChangeWorkspaceFolders.event();
}
foundation::Event<IWorkspaceFoldersWillChangeEvent> WorkspaceService::onWillChangeWorkspaceFolders() const
{
    return m_onWillChangeWorkspaceFolders.event();
}

WorkbenchState WorkspaceService::getWorkbenchState() const
{
    if (m_folders.isEmpty())
        return WorkbenchState::EMPTY;
    return m_folders.size() == 1 ? WorkbenchState::FOLDER : WorkbenchState::WORKSPACE;
}

IWorkspace WorkspaceService::getWorkspace() const
{
    IWorkspace ws;
    ws.id = QStringLiteral("empty-window");
    ws.folders = toFolders(m_folders);
    if (m_folders.size() == 1)
    {
        ws.uri = m_folders.first();
        ws.id = m_folders.first(); // 单目录：id 即 folder 路径（对位基准单目录 workspace id）
    }
    else if (m_folders.size() > 1)
    {
        ws.configuration = m_folders.first();
    }
    return ws;
}

std::optional<IWorkspaceFolder> WorkspaceService::getWorkspaceFolder(const QString &resource) const
{
    const QString hit = longestContainingFolder(m_folders, resource);
    if (hit.isEmpty())
        return std::nullopt;
    return toFolder(hit, indexOf(hit));
}

bool WorkspaceService::isCurrentWorkspace(const QString &workspaceIdOrFolder) const
{
    if (m_folders.isEmpty())
        return workspaceIdOrFolder == QStringLiteral("empty-window");
    if (m_folders.size() == 1)
        return QDir::cleanPath(workspaceIdOrFolder) == m_folders.first();
    return workspaceIdOrFolder == m_folders.first();
}

bool WorkspaceService::isInsideWorkspace(const QString &resource) const
{
    return !longestContainingFolder(m_folders, resource).isEmpty();
}

bool WorkspaceService::hasWorkspaceData() const { return !m_folders.isEmpty(); }

QStringList WorkspaceService::workspaceFolders() const { return m_folders; }
QString WorkspaceService::rootPath() const { return m_folders.size() == 1 ? m_folders.first() : QString(); }
bool WorkspaceService::isMultiRoot() const { return m_folders.size() > 1; }
bool WorkspaceService::isEmpty() const { return m_folders.isEmpty(); }
int WorkspaceService::indexOf(const QString &folder) const { return m_folders.indexOf(QDir::cleanPath(folder)); }

bool WorkspaceService::setFolders(const QStringList &folders)
{
    const QStringList next = normalizeFolders(folders);
    if (next == m_folders)
        return false;

    const WorkbenchState before = getWorkbenchState();
    IWorkspaceFoldersChangeEvent diff;
    for (const QString &oldFolder : m_folders)
        if (!next.contains(oldFolder))
            diff.removed.append(toFolder(oldFolder, 0));
    for (const QString &newFolder : next)
        if (!m_folders.contains(newFolder))
            diff.added.append(toFolder(newFolder, 0));

    IWorkspaceFoldersWillChangeEvent will;
    will.changes = diff;
    will.fromCache = false;
    // 基准 will 事件先于变更 fire；join 承载为同步执行排入的回调。
    m_onWillChangeWorkspaceFolders.fire(will);

    m_folders = next;

    const WorkbenchState after = getWorkbenchState();
    if (after != before)
        m_onDidChangeWorkbenchState.fire(after);
    m_onDidChangeWorkspaceName.fire();
    m_onDidChangeWorkspaceFolders.fire(diff);
    return true;
}

} // namespace nextpilot::plotscope::workspace
