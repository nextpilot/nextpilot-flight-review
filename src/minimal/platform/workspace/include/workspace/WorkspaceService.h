#pragma once

#include "IWorkspaceContextService.h"

#include <QObject>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workspace {

// IWorkspaceContextService 的默认实现。文件夹在构造时注入并规范化（去尾斜杠、去重），
// 之后只读；因此 rootPath/indexOf 的比较口径稳定。实例归组合根，非全局单例。
class WorkspaceService final : public QObject, public IWorkspaceContextService
{
    Q_OBJECT
public:
    // folders 由组合根从启动参数注入；构造后工作区面只读。
    explicit WorkspaceService(const QStringList &folders = {}, QObject *parent = nullptr);

    QStringList workspaceFolders() const override;
    QString rootPath() const override;
    bool isMultiRoot() const override;
    bool isEmpty() const override;
    int indexOf(const QString &folder) const override;

private:
    const QStringList m_folders;
};

} // namespace nextpilot::plotscope::workspace
