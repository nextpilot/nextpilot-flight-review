#pragma once

#include <QPoint>
#include <QWidget>
#include <functional>

class QTreeView;
class QKeyEvent;
class QFileInfo;
class QBoxLayout;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench::files {

class ExplorerViewPaneContainer;
class ExplorerModel;

// File Explorer 活动实例读回面（refresh/collapse 命令需要摸到视图本体；基准走
// IExplorerService / viewsService.getViewWithId——本仓无 explorerService 抽象，
// 用进程级登记点承载，构造/析构维护，Qt 侧特例）。
ExplorerViewPaneContainer *activeExplorerView();
void setActiveExplorerView(ExplorerViewPaneContainer *view);

// 内置 File Explorer：自研 ExplorerModel（QAbstractItemModel，排除表过滤 +
// 懒加载 + watcher 同步；QFileSystemModel+QSortFilterProxyModel 组合在 Qt 6.8.3
// 有过滤场景下持久索引越界崩溃，见 explorerModel.h 顶部裁决）+ QTreeView，
// 根为工作区文件夹。
// 双击文件 → 走工作台编辑器推荐链路：先 IEditorResolverService::resolveEditor，
// 文本回退内置文本编辑器，无匹配给诊断消息。
class ExplorerViewPaneContainer final : public QWidget
{
    Q_OBJECT

public:
    ExplorerViewPaneContainer(nextpilot::plotscope::workbench::Workbench &workbench, QString rootPath,
                              QWidget *parent = nullptr);
    ~ExplorerViewPaneContainer();

    QString rootPath() const { return m_rootPath; }
    bool openFile(const QString &path);

    // 对位基准 workbench.files.action.refreshFilesExplorer（explorerView.ts:1156）：
    // 模型强制重扫全部已加载节点并按旧展开集恢复（外部新增文件重新可见）。
    void refreshTree();
    // 对位基准 ExplorerView.collapseAll（explorerView.ts:1186 命令入口）：全树折叠。
    void collapseAll();

    // 键位分发装配口：由容器注入（闭包持有 model/context/commands），返回 true = 已处理。
    void setKeyDispatcher(std::function<bool(QKeyEvent *)> dispatcher) { m_keyDispatcher = std::move(dispatcher); }

private slots:
    // 文件树右键 → contextMenuService.showContextMenu（explorer/context）。
    void onCustomContextMenu(const QPoint &pos);

private:
    // 把聚焦资源写入 context keys（键位分发与右键菜单共用同一通道；对位基准
    // 命令 handler 经列表焦点取 resource）。
    void setFocusContextKeys(const QFileInfo &info) const;
    // 构建"模型 + 树"对象图并装入布局（初始化与 refreshTree 共用）。
    void buildTree();

    nextpilot::plotscope::workbench::Workbench &m_workbench;
    QString m_rootPath;
    ExplorerModel *m_model = nullptr;
    QTreeView *m_tree = nullptr;
    QBoxLayout *m_layout = nullptr;
    std::function<bool(QKeyEvent *)> m_keyDispatcher;
};

} // namespace nextpilot::plotscope::workbench::files
