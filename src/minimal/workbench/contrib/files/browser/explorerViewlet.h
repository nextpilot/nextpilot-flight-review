#pragma once

#include <QPoint>
#include <QWidget>

class QFileSystemModel;
class QIdentityProxyModel;
class QTreeView;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench::files {

// 内置 File Explorer：QFileSystemModel + QTreeView，根为工作区文件夹。
// 双击文件 → 走工作台编辑器推荐链路：先 IEditorResolverService::resolveEditor，
// 文本回退内置文本编辑器，无匹配给诊断消息。
class ExplorerViewPaneContainer final : public QWidget
{
    Q_OBJECT

public:
    ExplorerViewPaneContainer(nextpilot::plotscope::workbench::Workbench &workbench, QString rootPath,
                              QWidget *parent = nullptr);

    QString rootPath() const { return m_rootPath; }
    bool openFile(const QString &path);

private slots:
    // 文件树右键 → contextMenuService.showContextMenu（explorer/context）。
    void onCustomContextMenu(const QPoint &pos);

private:
    nextpilot::plotscope::workbench::Workbench &m_workbench;
    QString m_rootPath;
    QFileSystemModel *m_model = nullptr;
    QIdentityProxyModel *m_iconProxy = nullptr; // DecorationRole → Seti 文件图标（对齐 VSCode 文件树）
    QTreeView *m_tree = nullptr;
};

} // namespace nextpilot::plotscope::workbench::files
