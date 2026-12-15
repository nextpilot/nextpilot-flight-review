#pragma once

#include <QPoint>
#include <QWidget>
#include <functional>

class QFileSystemModel;
class QIdentityProxyModel;
class QTreeView;
class QKeyEvent;
class QFileInfo;
class QBoxLayout;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench::files {

class ExplorerViewPaneContainer;

// File Explorer 活动实例读回面（refresh/collapse 命令需要摸到视图本体；基准走
// IExplorerService / viewsService.getViewWithId——本仓无 explorerService 抽象，
// 用进程级登记点承载，构造/析构维护，Qt 侧特例）。
ExplorerViewPaneContainer *activeExplorerView();
void setActiveExplorerView(ExplorerViewPaneContainer *view);

// 内置 File Explorer：QFileSystemModel + FileIconProxyModel（QIdentityProxyModel，
// 1:1 镜像无过滤）+ QTreeView，根为工作区文件夹。
// files.exclude 过滤在**视图层**落地（QTreeView::setRowHidden 反应式应用，
// 决策逻辑在 files.contribution.h 纯函数）：E2 曾自研 ExplorerModel 承载过滤，
// 评审裁决底层模型/代理自研长期技术债过高而回退；QSortFilterProxyModel 开过滤
// 叠加 QFileSystemModel 动态填充在 Qt 6.8.3 有持久索引越界崩溃（7 探针实证），
// identity 代理不过滤、不受影响（E1 已实证稳定）。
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
    // 重建对象图强制重扫并按旧展开集恢复（外部新增文件重新可见）。
    void refreshTree();
    // 对位基准 ExplorerView.collapseAll（explorerView.ts:1186 命令入口）：全树折叠。
    void collapseAll();

    // 键位分发装配口：由容器注入（闭包持有 proxy/model/context/commands），返回 true = 已处理。
    void setKeyDispatcher(std::function<bool(QKeyEvent *)> dispatcher) { m_keyDispatcher = std::move(dispatcher); }

private slots:
    // 文件树右键 → contextMenuService.showContextMenu（explorer/context）。
    void onCustomContextMenu(const QPoint &pos);

private:
    // 把聚焦资源写入 context keys（键位分发与右键菜单共用同一通道；对位基准
    // 命令 handler 经列表焦点取 resource）。
    void setFocusContextKeys(const QFileInfo &info) const;
    // 构建"模型 + 代理 + 树"对象图并装入布局（初始化与 refreshTree 共用）。
    void buildTree();
    // files.exclude 视图层落地：对 proxyParent 下已加载行应用 setRowHidden
    // （排除表命中隐藏；QFileSystemModel 懒加载/外部增删经 rowsInserted 陆续到达，
    // 逐批覆盖；layoutChanged 会清 hidden 标记，需重应用）。对位基准
    // explorerViewer.ts FilesFilter 的隐藏效果。
    void applyExcludeHiding(const QModelIndex &proxyParent);
    // 递归版：layoutChanged 后对根层 + 已展开的已加载层重应用。
    void applyExcludeHidingRecursive(const QModelIndex &proxyParent);

    nextpilot::plotscope::workbench::Workbench &m_workbench;
    QString m_rootPath;
    QFileSystemModel *m_model = nullptr;
    QIdentityProxyModel *m_iconProxy = nullptr; // DecorationRole → Seti 文件图标 / codicon 目录两态
    QTreeView *m_tree = nullptr;
    QBoxLayout *m_layout = nullptr;
    std::function<bool(QKeyEvent *)> m_keyDispatcher;
};

} // namespace nextpilot::plotscope::workbench::files
