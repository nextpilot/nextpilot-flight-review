#pragma once

#include "IWorkspaceService.h"

#include <QObject>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workspace {

// IWorkspaceService 的默认实现。工作区文件夹在读时规范化（去尾斜杠、去重），
// 保证 rootUri/indexOf 的比较口径稳定。实例归组合根，非全局单例。
class WorkspaceService final : public QObject, public IWorkspaceService
{
    Q_OBJECT
public:
    explicit WorkspaceService(QObject *parent = nullptr);

    QStringList workspaceFolders() const override;
    void setWorkspaceFolders(const QStringList &folders) override;
    QString rootUri() const override;
    bool isMultiRoot() const override;
    bool isEmpty() const override;
    int indexOf(const QString &folder) const override;

Q_SIGNALS:
    void didChangeWorkspaceFolders(const QStringList &folders);

private:
    QStringList m_folders;
};

} // namespace nextpilot::plotscope::workspace
