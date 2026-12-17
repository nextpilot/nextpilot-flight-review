#pragma once

// VSCode `workbench/services/configuration/browser/configurationService.ts` 的 WorkspaceService 对位
// （基准 export class WorkspaceService 全库唯一在该文件；platform/workspace/common/workspace.ts 只有数据结构）。
// 接口 IWorkspaceContextService 在 platform/workspace/common/workspace.h。

#include "platform/workspace/common/workspace.h"

#include <QObject>

namespace nextpilot::plotscope::workspace {

// IWorkspaceContextService 的默认实现。文件夹在构造时注入并规范化（去尾斜杠、去重），
// 之后可通过 setFolders 更新（对位基准工作区编辑路径），变更时真实 fire 四个事件。
// 实例归组合根，非全局单例。
class WorkspaceService final : public QObject, public IWorkspaceContextService
{
    Q_OBJECT
public:
    explicit WorkspaceService(const QStringList &folders = {}, QObject *parent = nullptr);

    // --- IWorkspaceContextService 基准事件 ---
    foundation::Event<WorkbenchState> onDidChangeWorkbenchState() const override;
    foundation::Event<void> onDidChangeWorkspaceName() const override;
    foundation::Event<IWorkspaceFoldersChangeEvent> onDidChangeWorkspaceFolders() const override;
    foundation::Event<IWorkspaceFoldersWillChangeEvent> onWillChangeWorkspaceFolders() const override;

    // --- IWorkspaceContextService 基准方法 ---
    IWorkspace getWorkspace() const override;
    WorkbenchState getWorkbenchState() const override;
    std::optional<IWorkspaceFolder> getWorkspaceFolder(const QString &resource) const override;
    bool isCurrentWorkspace(const QString &workspaceIdOrFolder) const override;
    bool isInsideWorkspace(const QString &resource) const override;
    bool hasWorkspaceData() const override;

    // --- 本仓兼容 facade ---
    QStringList workspaceFolders() const override;
    QString rootPath() const override;
    bool isMultiRoot() const override;
    bool isEmpty() const override;
    int indexOf(const QString &folder) const override;

    // 更新根文件夹：对位基准工作区编辑后服务收到新 folders；先 fire will，再改数据，再 fire did。
    // 返回是否真的发生变化（相同集合直接返回 false，不发事件——对位基准 diff 语义）。
    bool setFolders(const QStringList &folders);

private:
    mutable foundation::Emitter<WorkbenchState> m_onDidChangeWorkbenchState;
    mutable foundation::Emitter<void> m_onDidChangeWorkspaceName;
    mutable foundation::Emitter<IWorkspaceFoldersChangeEvent> m_onDidChangeWorkspaceFolders;
    mutable foundation::Emitter<IWorkspaceFoldersWillChangeEvent> m_onWillChangeWorkspaceFolders;
    QStringList m_folders;
};

} // namespace nextpilot::plotscope::workspace
