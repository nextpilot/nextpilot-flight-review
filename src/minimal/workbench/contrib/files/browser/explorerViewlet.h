#pragma once

#include <QTimer>

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <QModelIndex>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <memory>
#include <vector>

class QFileSystemModel;
class QIdentityProxyModel;
class QTreeView;
class QKeyEvent;
class QFileInfo;
class QBoxLayout;
class QListWidget;
class QStackedLayout;
class QStyledItemDelegate;

namespace nextpilot::plotscope::base {
class IDisposable;
}

namespace nextpilot::plotscope::workbench {
class Workbench;
class ViewsRegistry;
class ViewProviderService;
class EditorResolverService;
namespace settings {
class ConfigurationService;
}
}

namespace nextpilot::plotscope::workbench::files {

class ExplorerViewPaneContainer;

// 文件树缩进参考线的纯几何裁决（1:1 对位 VSCode vs/base/browser/ui/tree/abstractTree.ts
// 的 TreeRenderer::_renderIndentGuides —— 基准无独立 IndentGuidesRenderer 类，逻辑内嵌
// TreeRenderer；渲染开关 renderIndentGuides 默认 onHover）。基准没有独立文件，
// 原先的 explorerIndentGuides.h 已并回本文件（承载者就是文件树视图）。
// 基准语义：
// - 每行画 depth 条 guide（列 0..depth-1，行全高），归属节点 = 该行的深度 level 祖先；
// - guide 画在缩进列左缘（基准 .indent-guide 的 border-left），与列内 twistie 水平错开，
//   不做纵向断孔（基准靠 indent 容器宽度 -16px 预留 twistie，同为水平避让）；
// - hover 期间全树全部 guide 可见：active 链（focus/selection 产生）用
//   tree.indentGuidesStroke，其余用 tree.inactiveIndentGuidesStroke（active 色 40% alpha）；
// - 不悬停：全部隐藏（基准 CSS .monaco-list:hover 才置 opacity:1）。

// 行的可见层级，与 QTreeView 的 branch 几何同口径：从 rootIndex 起算，rootIndex 的
// 直接子节点为 0。不能按 parent().isValid() 一路数到模型根——文件树用 setRootIndex
// 隐藏了根，隐藏根也是 valid 的，多算这一层会让所有导引线相对 twistie 错位一列
// （穿透展开箭头、连接段落到错误缩进列）。
inline int explorerViewDepth(const QModelIndex &index, const QModelIndex &rootIndex)
{
    int depth = 0;
    for (QModelIndex p = index.parent(); p.isValid() && p != rootIndex; p = p.parent())
        ++depth;
    return depth;
}

// guide 归属节点：行在可见深度 level 的祖先。对位基准 _renderIndentGuides 从 node
// 沿 parent 链向上收集（每个 parent 一条 guide，画在该 parent 所在缩进列）。
// level ∈ [0, explorerViewDepth(index, rootIndex))；level 越界返回无效 index。
inline QModelIndex explorerGuideOwner(const QModelIndex &index, int level, const QModelIndex &rootIndex)
{
    const int depth = explorerViewDepth(index, rootIndex);
    if (level < 0 || level >= depth)
        return {};
    QModelIndex p = index;
    for (int d = depth; d > level && p.isValid(); --d)
        p = p.parent();
    return p;
}

// File Explorer 活动实例读回面（refresh/collapse 命令需要摸到视图本体；基准走
// IExplorerService / viewsService.getViewWithId——本仓无 explorerService 抽象，
// 用进程级登记点承载，构造/析构维护，Qt 侧特例）。
ExplorerViewPaneContainer *activeExplorerView();
void setActiveExplorerView(ExplorerViewPaneContainer *view);

// 内置 File Explorer：QFileSystemModel + FileIconProxyModel（QIdentityProxyModel，
// 1:1 镜像无过滤）+ QTreeView，根为工作区文件夹。
// files.exclude 过滤在**视图层**落地（QTreeView::setRowHidden 反应式应用，
// 决策逻辑在 files.contribution.h 纯函数）。底层模型/代理不自研：
// QSortFilterProxyModel 开过滤叠加 QFileSystemModel 动态填充在 Qt 6.8.3 会持久索引
// 越界崩溃，identity 代理不过滤、不受影响。
// 双击文件 → 走工作台编辑器推荐链路：先 IEditorResolverService::resolveEditor，
// 文本回退内置文本编辑器，无匹配给诊断消息。
//
// 容器结构（六项承载）：
//   ① EmptyView：工作区根未打开/无子项时占位（"No Folder Opened" + New File/Folder
//      按钮直呼既有命令，对位基准 emptyView.ts 的空态占位）；
//   ② OPEN EDITORS 子视图：对接 EditorPart 组模型（数据源 EditorService::openedEditors
//      对位基准 IEditorService.getEditors），列表/dirty 徽章/中键关闭/右键菜单
//      openEditorsContext；默认隐藏，标题条开合；
//   ③ explorer.* 配置消费（autoReveal/confirmDelete/incrementalNaming/enableDragAndDrop/
//      openEditors.visible/openEditors.sortOrder；schema 在 explorerFileContrib 注册）；
//   ④ 外观：行高 22px 委托（基准 delegate 22px）、twistie chevron（drawBranches 自绘）；
//   ⑤ 多选（ExtendedSelection，选中集写 context keys 参与删除/剪切/粘贴）+ 拖拽
//      （树内拖=移动、Ctrl 拖=复制、外部拖入=导入；目标判定在 explorerDropTarget.h 纯函数）；
//   ⑥ inline 编辑（rename/newFile/newFolder 走树内编辑器：默认选中 basename、Enter/Escape、
//      输入即换图标、滚动取消；对位基准 InlineEditInputBox）。
class ExplorerViewPaneContainer final : public QWidget
{
    Q_OBJECT

public:
    ExplorerViewPaneContainer(nextpilot::plotscope::workbench::Workbench &workbench, QString rootPath,
                              QWidget *parent = nullptr);
    ~ExplorerViewPaneContainer() override;

    QString rootPath() const { return m_rootPath; }
    bool openFile(const QString &path);
    // 空态判定（EmptyView 页面当前可见）：inline 编辑需要可见树行，空态下命令
    // （newFile/newFolder）降级 dialog 输入——fileActions handler 读回。
    bool isEmptyState() const;

    // 对位基准 workbench.files.action.refreshFilesExplorer（explorerView.ts:1156）：
    // 重建对象图强制重扫并按旧展开集恢复（外部新增文件重新可见）。
    void refreshTree();
    // 展开集恢复的一轮尝试：按路径深度从浅到深展开 pending 中的目录，成功的从 pending 移除。
    // QFileSystemModel 逐目录异步加载，调用点由新模型的 directoryLoaded 驱动（不靠固定超时）。
    void restorePendingExpand();
    // 对位基准 ExplorerView.collapseAll（explorerView.ts:1186 命令入口）：全树折叠。
    void collapseAll();

    // 键位分发装配口：由容器注入（闭包持有 proxy/model/context/commands），返回 true = 已处理。
    void setKeyDispatcher(std::function<bool(QKeyEvent *)> dispatcher) { m_keyDispatcher = std::move(dispatcher); }

    // inline 编辑入口（fileActions.contribution 的 rename/newFile/newFolder 命令改走这里；
    // 对位基准 ExplorerView 的 rename/edit/New File 流程）：
    //   startInlineRename     对位 F2 / renameFile：行内输入，默认选中 basename。
    //   startInlineCreateFile 对位 explorer.newFile：在聚焦目录（或树根）下行内输入，
    //                         Enter 创建空文件并选中。
    //   startInlineCreateFolder 对位 explorer.newFolder：Enter 创建目录并选中。
    void startInlineRename(const QString &path);
    void startInlineCreateFile(const QString &parentDir);
    void startInlineCreateFolder(const QString &parentDir);

private slots:
    // 文件树右键 → contextMenuService.showContextMenu（explorer/context）。
    void onCustomContextMenu(const QPoint &pos);
    // OPEN EDITORS 条目右键 → openEditorsContext（对位基准 MenuId.OpenEditorsContext）。
    void onOpenEditorsContextMenu(const QPoint &pos);

protected:
    // inline 编辑器的 Escape 事件过滤（revert 取消；对位基准 InlineEditInputBox）。
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // 把聚焦资源写入 context keys（键位分发与右键菜单共用同一通道；对位基准
    // 命令 handler 经列表焦点取 resource）。
    void setFocusContextKeys(const QFileInfo &info) const;
    // 构建"模型 + 代理 + 树"对象图并装入布局（初始化与 refreshTree 共用）。
    void buildTree();
    // files.exclude 视图层落地：对 proxyParent 下已加载行应用 setRowHidden
    // （排除表命中隐藏；QFileSystemModel 懒加载/外部增删经 rowsInserted 陆续到达，
    // 逐批覆盖；layoutChanged 会清 hidden 标记，需重应用）。对位基准
    // explorerViewer.ts FilesFilter 的隐藏效果。排除集含用户 files.exclude 配置。
    void applyExcludeHiding(const QModelIndex &proxyParent);
    // 递归版：layoutChanged 后对根层 + 已展开的已加载层重应用。
    void applyExcludeHidingRecursive(const QModelIndex &proxyParent);

    // ---- EmptyView 空态占位 ----
    // 空态判定：工作区根未打开（rootPath 空）或根无子项（模型层口径，排除行不计数）。
    // rowsInserted/modelReset/rootIndex 变化后同步占位显隐。
    void updateEmptyState();
    // EmptyView 按钮落点：以树根为聚焦资源执行 newFile/newFolder 命令。
    void runEmptyViewCommand(const QString &commandId);

    // ---- OPEN EDITORS 子视图 ----
    void buildOpenEditors();
    // 从 EditorPart 组模型刷新列表（title/dirty/active 对位基准 OpenEditorsView）。
    void refreshOpenEditors();
    // 条目点击 → 激活该编辑器（openEditor 幂等置前）；中键 → 关闭该编辑器
    // （激活 + 既有 close 命令，禁碰页签本体）。
    void activateOpenEditor(int row);
    void closeOpenEditor(int row);

    // ---- 多选 ----
    // 选中集（第 0 列，源路径；对位基准 getMultiSelectedResources：无多选时 = 焦点项）。
    QStringList selectedPaths() const;
    // 把选中集写入 context keys（explorerResourceMultiSelection；单选时保持既有单键语义）。
    void setSelectionContextKeys() const;

    // ---- 拖拽 ----
    // drop 落点（树视图 dropEvent 转译后的统一入口）：目标判定（explorerDropTarget.h
    // 纯函数 findValidDropTarget 对位基准 findValidPasteFileTarget）→ handleDrop。
    bool handleDropAt(const QStringList &paths, const QString &targetPath, bool copy, bool fromExternal);
    // 确认 + 执行（树内拖=移动、Ctrl 拖=复制、外部拖入=导入；增量命名与 paste 同口径）。
    bool handleDrop(const QStringList &paths, const QString &targetDir, bool copy, bool fromExternal);

    // ---- inline 编辑状态 ----
    enum class InlineMode
    {
        None,
        Rename,
        CreateFile,
        CreateFolder
    };
    void startInlineEdit(InlineMode mode, const QModelIndex &proxyIndex, const QString &initialName);
    void finishInlineEdit(const QString &text); // Enter 提交（rename/create 的统一落点）
    void cancelInlineEdit();                    // Escape/滚动/失焦取消

    // ---- explorer.* 配置读回 ----
    bool settingBool(const QString &key, bool fallback) const;
    QString settingString(const QString &key, const QString &fallback) const;
    int settingInt(const QString &key, int fallback) const;
    // 编辑器-文件映射缺失前的 autoReveal 消费：打开文件成功后按配置 reveal/选中。
    void revealInTree(const QString &path);

    nextpilot::plotscope::workbench::Workbench &m_workbench;
    QString m_rootPath;
    QFileSystemModel *m_model = nullptr;
    QIdentityProxyModel *m_iconProxy = nullptr; // DecorationRole → Seti 文件图标 / codicon 目录两态
    QTreeView *m_tree = nullptr;
    QBoxLayout *m_layout = nullptr;
    std::function<bool(QKeyEvent *)> m_keyDispatcher;

    // 树与空态占位共居的堆叠层（page0=树，page1=EmptyView）。
    QStackedLayout *m_stack = nullptr;
    QWidget *m_emptyView = nullptr;

    // OPEN EDITORS 子视图（标题条 + 列表；默认隐藏）。
    QWidget *m_openEditorsPane = nullptr;
    QListWidget *m_openEditorsList = nullptr;
    // 已订阅 onDidModelChange 的组模型（refreshOpenEditors 懒补订，防重复订阅）。
    QSet<const void *> m_groupModelSubscribed;
    // refresh 重建后尚未恢复展开态的目录（绝对路径）；directoryLoaded 每到一个目录重试一轮，
    // 并配一个短周期异步重试兜底（代理行映射、视图首帧可能晚于目录加载一个事件循环）。
    QSet<QString> m_pendingExpand;
    QTimer m_expandRestoreTimer;
    int m_expandRestoreTries = 0;
    // 列表行 → (viewType, resource, mime, dirty)：refreshOpenEditors 填充。
    struct OpenEditorRow
    {
        QString viewType;
        QString resource;
        QString mime;
        QString title;
        bool dirty = false;
        bool active = false;
    };
    QList<OpenEditorRow> m_openEditorRows;

    // inline 编辑态。
    InlineMode m_inlineMode = InlineMode::None;
    QModelIndex m_inlineIndex; // rename：目标行；create：父目录行
    QString m_inlineParent;    // create 的父目录
    QStyledItemDelegate *m_delegate = nullptr;

    // 配置订阅句柄（dispose 撤销；explorer.* 变化时重应用显隐/列表）。
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_configSubscription;
    // 组模型变化订阅句柄（OPEN EDITORS 列表同步；析构撤销）。
    std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>> m_groupModelSubscriptions;
};

// 内置文件能力的激活体（对位 explorerViewlet.ts ExplorerViewletViewsContribution）。
// 归位判据：基准把它声明在 explorerViewlet.ts（与 ExplorerViewPaneContainer 同文件），
// files.contribution.ts 只是注册点，因此声明落本文件、注册留在 explorerFileContrib。
class ExplorerViewletViewsContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                               public nextpilot::plotscope::base::IDisposable
{
public:
    // 对位基准：ctor 由 InstantiationService 用 ServicesAccessor 解析，装配在构造期完成
    // （原 initialize 逻辑并入此处）。marker 接口无 initialize 钩子。
    explicit ExplorerViewletViewsContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~ExplorerViewletViewsContribution() override = default;

    // IDisposable：反激活时按 owner 整批撤销。
    void dispose() override;

private:
    // 声明 + provider 三块按 owner 整批撤（失败回滚与 dispose 共用）。
    void rollback(const QString &owner);

    nextpilot::plotscope::workbench::ViewsRegistry *m_declarations = nullptr;
    nextpilot::plotscope::workbench::ViewProviderService *m_providers = nullptr;
    nextpilot::plotscope::workbench::EditorResolverService *m_editorResolver = nullptr;
    // explorer.* / files.exclude 设置 schema 声明面（declare/undeclare 对称）。
    nextpilot::plotscope::workbench::settings::ConfigurationService *m_configSpecs = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_viewRegistration;
};

} // namespace nextpilot::plotscope::workbench::files
