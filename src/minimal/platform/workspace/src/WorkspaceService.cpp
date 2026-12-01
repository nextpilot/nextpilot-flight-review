#include "workspace/WorkspaceService.h"

#include <QDir>

namespace nextpilot::plotscope::workspace {

WorkspaceService::WorkspaceService(QObject *parent) : QObject(parent) {}

QStringList WorkspaceService::workspaceFolders() const { return m_folders; }

void WorkspaceService::setWorkspaceFolders(const QStringList &folders)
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
    if (normalized == m_folders)
        return;
    m_folders = std::move(normalized);
    Q_EMIT didChangeWorkspaceFolders(m_folders);
}

QString WorkspaceService::rootUri() const { return m_folders.size() == 1 ? m_folders.first() : QString(); }

bool WorkspaceService::isMultiRoot() const { return m_folders.size() > 1; }

bool WorkspaceService::isEmpty() const { return m_folders.isEmpty(); }

int WorkspaceService::indexOf(const QString &folder) const { return m_folders.indexOf(QDir::cleanPath(folder)); }

} // namespace nextpilot::plotscope::workspace
