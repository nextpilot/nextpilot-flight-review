#include "workspace/WorkspaceService.h"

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
} // namespace

WorkspaceService::WorkspaceService(const QStringList &folders, QObject *parent)
    : QObject(parent), m_folders(normalizeFolders(folders))
{
}

QStringList WorkspaceService::workspaceFolders() const { return m_folders; }

QString WorkspaceService::rootPath() const { return m_folders.size() == 1 ? m_folders.first() : QString(); }

bool WorkspaceService::isMultiRoot() const { return m_folders.size() > 1; }

bool WorkspaceService::isEmpty() const { return m_folders.isEmpty(); }

int WorkspaceService::indexOf(const QString &folder) const { return m_folders.indexOf(QDir::cleanPath(folder)); }

} // namespace nextpilot::plotscope::workspace
