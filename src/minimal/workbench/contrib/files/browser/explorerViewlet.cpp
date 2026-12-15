#include "explorerIndentGuides.h"
#include "platform/notification/common/notification.h"
#include "explorerViewlet.h"
#include "explorerFileContrib.h"
#include "files.contribution.h"       // files.exclude 默认表决策纯函数（对位 files.contribution.ts）
#include "fileActions.contribution.h" // 键位表纯函数（对位 fileActions.contribution.ts 键位规则）

#include "workbench.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/common/editor/editorInput.h"
// 右键菜单宿主 + menuId 渲染（explorer/context）。
#include "platform/actions/common/actions.h" // MenuId（基准 actions.ts 同文件）
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuMenuDelegate
#include "platform/contextview/browser/contextMenuService.h"

#include "workbench/services/themes/browser/workbenchThemeService.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QIdentityProxyModel>
#include <QKeyEvent>
#include <QPointer>
#include <QSet>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPainter>

#include <algorithm>
#include <functional>
#include <vector>
#include <QTreeView>
#include <QVBoxLayout>
#include <QScrollBar>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 活动实例登记槽（refresh/collapse 命令的视图读回面；构造/析构维护）。
QPointer<ExplorerViewPaneContainer> &activeViewSlot()
{
    static QPointer<ExplorerViewPaneContainer> instance;
    return instance;
}
} // namespace

ExplorerViewPaneContainer *activeExplorerView() { return activeViewSlot().data(); }

void setActiveExplorerView(ExplorerViewPaneContainer *view) { activeViewSlot() = view; }

namespace {

// 文件树缩进参考线（1:1 对位 VSCode vs/base/browser/ui/tree/abstractTree.ts 的
// TreeRenderer::_renderIndentGuides + 其 CSS，renderIndentGuides 默认 onHover）：
// - 悬停才显：基准 CSS `.monaco-list:hover .monaco-tl-indent > .indent-guide { opacity:1 }`
//   ——悬停期间**全树所有行、所有缩进列**的 guide 都可见，离开全隐；
// - 双色：active 链（focus/selection 产生，见 isActiveGuideNode）用
//   tree.indentGuidesStroke；其余 guide 用 tree.inactiveIndentGuidesStroke
//   （基准 = transparent(active, 0.4)，activity 无关 hover）；
// - 1px 细线：cosmetic pen，1 物理像素（不随 DPI 缩放变粗）；
// - 与 twistie 同列、纵向避开三角形：guide 画在缩进列**中心**（即三角形所在列）；
//   本行自己的 twistie 在最内层（level == depth-1）且行有子时，该层 guide 从
//   三角形**下缘**起画（不与图标重叠），其余层整行贯通。
// 几何裁决（depth 口径 / guide 归属）在 explorerIndentGuides.h 纯函数，可单测。
class ExplorerTreeView final : public QTreeView
{
public:
    explicit ExplorerTreeView(QWidget *parent = nullptr) : QTreeView(parent)
    {
        // active 集由 focus/selection/展开态驱动（基准 _onDidChangeActiveNodes）：
        // 任一变化都影响其他行 guide 的颜色，需全视口重绘。
        connect(this, &QTreeView::expanded, this, [this] { viewport()->update(); });
        connect(this, &QTreeView::collapsed, this, [this] { viewport()->update(); });
        if (selectionModel())
        {
            connect(selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] { viewport()->update(); });
            connect(selectionModel(), &QItemSelectionModel::currentChanged, this, [this] { viewport()->update(); });
        }
        // 基准 CSS .monaco-list:hover 的进/出开关。Enter/Leave 发给的是 viewport 子件，
        // QAbstractScrollArea 只把鼠标事件转发给 view 本体，Enter/Leave 走不到
        // enterEvent/leaveEvent——所以挂在 viewport 的过滤器上收。
        viewport()->installEventFilter(this);
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == viewport() && (event->type() == QEvent::Enter || event->type() == QEvent::Leave))
        {
            const bool active = event->type() == QEvent::Enter;
            if (m_hoverActive != active)
            {
                m_hoverActive = active;
                viewport()->update();
            }
        }
        return QTreeView::eventFilter(watched, event);
    }

protected:
    void drawBranches(QPainter *painter, const QRect &rect, const QModelIndex &index) const override
    {
        QTreeView::drawBranches(painter, rect, index);
        // 基准 onHover：不悬停全隐；悬停中每行画 depth 条 guide（根层行 depth=0 无 guide）。
        if (!index.isValid() || !m_hoverActive)
            return;
        const QModelIndex root = rootIndex();
        const int depth = explorerViewDepth(index, root);
        if (depth <= 0)
            return;

        const QColor activeCol = WorkbenchThemeService::themeColor(QStringLiteral("tree.indentGuidesStroke"));
        if (!activeCol.isValid())
            return;
        QColor inactiveCol = WorkbenchThemeService::themeColor(QStringLiteral("tree.inactiveIndentGuidesStroke"));
        if (!inactiveCol.isValid())
            inactiveCol = activeCol; // token 未登记时兜底为 active 色

        painter->save();
        // rect 覆盖该行的全部祖先缩进列；第 level 条 guide 画在列中心（与三角形同列）。
        const int indent = indentation();
        const int twistieX = indent / 2;                     // PE_IndicatorBranch 在格内水平居中
        const bool ownTwistie = model()->hasChildren(index); // 本行最内层格是否显示三角形
        const int twistieBottom = rect.center().y() + 5;     // 居中 9px 图标的下缘 + 1px 间隙
        for (int level = 0; level < depth; ++level)
        {
            const int gx = rect.left() + level * indent + twistieX;
            if (gx > rect.right())
                break;
            // 本行自己的 twistie（level == depth-1 且有子）：guide 从三角形下缘起画；
            // 其余层整行贯通。
            const int y0 = (ownTwistie && level == depth - 1) ? twistieBottom : rect.top();
            QPen pen(isActiveGuideNode(explorerGuideOwner(index, level, root)) ? activeCol : inactiveCol);
            pen.setWidth(1);
            pen.setCosmetic(true); // 1 物理像素：高 DPI 下不放大，对位 VSCode 细线
            painter->setPen(pen);
            painter->drawLine(gx, y0, gx, rect.bottom());
        }
        painter->restore();
    }

private:
    // guide 高亮判定，对位基准 _onDidChangeActiveNodes：对每个 focus/selection 节点 N——
    // N 已展开且有子 → N 自身进 active 集；否则 N 的父进 active 集。
    // guide 归属节点（owner）在 active 集中 → 用高亮色。
    bool isActiveGuideNode(const QModelIndex &owner) const
    {
        if (!owner.isValid() || selectionModel() == nullptr)
            return false;
        for (const QModelIndex &n : activeSeedRows())
        {
            if (model()->hasChildren(n) && isExpanded(n))
            {
                if (n == owner)
                    return true;
            }
            else if (n.parent() == owner)
            {
                return true;
            }
        }
        return false;
    }

    // active 种子行：currentIndex + 全部选中行（第一列；QTreeView 的选择以第 0 列承载）。
    std::vector<QModelIndex> activeSeedRows() const
    {
        std::vector<QModelIndex> rows;
        const QModelIndex cur = currentIndex();
        if (cur.isValid())
            rows.push_back(cur.siblingAtColumn(0));
        const auto selected = selectionModel()->selectedRows(0);
        rows.insert(rows.end(), selected.begin(), selected.end());
        return rows;
    }

    // 基准 CSS .monaco-list:hover 的进/出开关（整树显隐，与具体悬停行无关）。
    bool m_hoverActive = false;

protected:
    // 文件树键位表（基准 fileActions.contribution.ts 键位规则）：映射交给容器装配的
    // 分发器（闭包持有 proxy/model/context/commands），命中即消费事件，否则回落基类。
    void keyPressEvent(QKeyEvent *event) override
    {
        if (m_keyDispatcher && m_keyDispatcher(event))
            return;
        QTreeView::keyPressEvent(event);
    }

public:
    void setKeyDispatcher(std::function<bool(QKeyEvent *)> dispatcher) { m_keyDispatcher = std::move(dispatcher); }

    // 视图重排失效钩子：sortingEnabled 下 dataChanged 会触发视图内部 relayout，
    // 重建 viewItems 并清掉全部 setRowHidden 标记——files.exclude 的视图层隐藏
    // 需要在基类处理完后重应用（容器装配回调）。rowsInserted/layoutChanged/modelReset
    // 走模型侧信号，这里补齐"模型不发结构信号、视图却重排"的窗口。
    void setOnViewReset(std::function<void()> onReset) { m_onViewReset = std::move(onReset); }

protected:
    void dataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                     const QVector<int> &roles = QVector<int>()) override
    {
        QTreeView::dataChanged(topLeft, bottomRight, roles);
        if (m_onViewReset)
            m_onViewReset();
    }

    // 绘制前兜底重应用：viewItems 的 hidden 标记在首次布局/任何内部 relayout 时都会
    // 被重建清零（清零点全在视图内部，模型侧信号覆盖不全）。paintEvent 是唯一
    // 保证"用户所见即排除表口径"的钩子；setRowHidden 自身不触发重绘，无递归风险。
    void paintEvent(QPaintEvent *event) override
    {
        fprintf(stderr, "[DBG] paintEvent fired\n");
        if (m_onViewReset)
            m_onViewReset();
        QTreeView::paintEvent(event);
    }

private:
    std::function<bool(QKeyEvent *)> m_keyDispatcher;
    std::function<void()> m_onViewReset;
};

// 文件树图标（对位 VSCode getIconClasses → fileIconTheme 的 DecorationRole）：
// QFileSystemModel 的原生 DecorationRole 走系统主题图标，不认 Seti；用 identity 代理
// 只覆盖第 0 列的 DecorationRole，从 WorkbenchThemeService::fileIconFor 取 Seti 彩色
// 图标（纯路径口径）。目录按基准真实行为渲染 codicon folder/folder-opened 两态单色
// 图标（默认文件图标主题 = Seti 且 hasFolderIcons=false，vs-seti-icon-theme.json 无
// folder 定义——codicon 两态随主题着色才是 1.148.0 的事实口径）。
// 主题切换：fileIconFor 按 activeTheme 选 light/dark 资源，themeChanged 时发
// dataChanged 让树重绘。identity 代理 1:1 镜像、**不过滤**——QSFPM 开过滤叠加
// QFileSystemModel 动态填充在 Qt 6.8.3 有持久索引越界崩溃（7 探针实证），
// E2-R1 裁决过滤改视图层 setRowHidden，代理层保持 E1 稳定形态。
class FileIconProxyModel final : public QIdentityProxyModel
{
public:
    explicit FileIconProxyModel(QObject *parent = nullptr) : QIdentityProxyModel(parent) {}

    // 两态目录图标需要读树展开态；构造后注入。
    void setTree(QTreeView *tree) { m_tree = tree; }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override
    {
        if (role == Qt::DecorationRole && index.isValid() && index.column() == 0)
        {
            const auto *fs = qobject_cast<const QFileSystemModel *>(sourceModel());
            if (fs)
            {
                const QModelIndex src = mapToSource(index);
                if (fs->isDir(src))
                {
                    // 两态：收起 folder / 展开 folder-opened（codicon，主题单色着色）。
                    const QString name = (m_tree && m_tree->isExpanded(index)) ? QStringLiteral("folder-opened")
                                                                               : QStringLiteral("folder");
                    return WorkbenchThemeService::iconFor({name});
                }
                return WorkbenchThemeService::fileIconFor(fs->filePath(src));
            }
        }
        return QIdentityProxyModel::data(index, role);
    }

    // 主题切换：全树递归重绘（文件 Seti 资源与目录 codicon 都要重取）。
    void refreshIcons() { refreshSubtree(QModelIndex()); }

    // 展开态变化时刷新单行目录图标（folder ↔ folder-opened）。
    void refreshIndex(const QModelIndex &proxyIndex)
    {
        if (proxyIndex.isValid())
            Q_EMIT dataChanged(proxyIndex, proxyIndex, {Qt::DecorationRole});
    }

private:
    // 递归重绘已加载子树（未加载目录rowCount为0，后续 rowsInserted 后按需重取）。
    void refreshSubtree(const QModelIndex &parent)
    {
        const int rows = rowCount(parent);
        if (rows > 0)
            Q_EMIT dataChanged(index(0, 0, parent), index(rows - 1, 0, parent), {Qt::DecorationRole});
        for (int r = 0; r < rows; ++r)
        {
            const QModelIndex child = index(r, 0, parent);
            if (hasChildren(child))
                refreshSubtree(child);
        }
    }

    QTreeView *m_tree = nullptr;
};

} // namespace

ExplorerViewPaneContainer::ExplorerViewPaneContainer(Workbench &workbench, QString rootPath, QWidget *parent)
    : QWidget(parent), m_workbench(workbench)
{
    setObjectName(QStringLiteral("workbench.explorer.fileView"));

    const QFileInfo rootInfo(rootPath);
    if (!rootPath.isEmpty() && !rootInfo.isDir())
    {
        const QString text = QStringLiteral("工作区文件夹不存在，回退当前目录：%1").arg(rootPath);
        m_workbench.appendMessage(QStringLiteral("warn"), QStringLiteral("file-explorer"), text, rootPath);
        // 同一诊断经 notification 服务推送，UI 状态栏可订阅显示；log 仍保留完整上下文。
        if (auto *services = m_workbench.services())
            if (auto *notify = services->accessor().get(Extensions::NotificationService))
                notify->warn(text, QStringLiteral("file-explorer"));
    }
    m_rootPath = rootInfo.isDir() ? rootInfo.absoluteFilePath() : QDir::currentPath();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_layout = layout;

    buildTree();

    // 换肤时 Seti 文件图标与目录 codicon 都重取（对位基准文件图标主题跟随 color theme）。
    if (auto *theme = m_workbench.themeManager())
        connect(theme, &WorkbenchThemeService::themeChanged, this,
                [this]() { static_cast<FileIconProxyModel *>(m_iconProxy)->refreshIcons(); });

    // 活动实例登记：refresh/collapse 命令经 activeExplorerView() 读回。
    setActiveExplorerView(this);
}

ExplorerViewPaneContainer::~ExplorerViewPaneContainer()
{
    if (activeExplorerView() == this)
        setActiveExplorerView(nullptr);
}

// 构建"模型 + 代理 + 树"对象图并装入布局。初始化与 refreshTree 共用：refresh 走
// 整树重建（全新对象图），模型/代理层与 E1 完全一致（QFileSystemModel + 无过滤
// identity 代理，E1 已实证稳定）；过滤在视图层 applyExcludeHiding 落地。
void ExplorerViewPaneContainer::buildTree()
{
    // 旧对象图立即删除（按依赖反向：树 → 代理 → 模型）。不用 deleteLater：
    // 延迟删除会让旧树在本轮事件循环里仍是 child（同名 findChild 拿到僵尸对象，
    // 其后旧对象被回收时外部仍持旧句柄——悬空访问段错误的根源）。
    // 本函数只在命令 handler/构造路径调用，调用点不重入事件循环，立即删除安全。
    QTreeView *oldTree = m_tree;
    QIdentityProxyModel *oldProxy = m_iconProxy;
    QFileSystemModel *oldModel = m_model;
    m_tree = nullptr;
    m_iconProxy = nullptr;
    m_model = nullptr;
    delete oldTree;
    delete oldProxy;
    delete oldModel;

    m_model = new QFileSystemModel(this);
    // dotfile 默认显示（对位基准 files.exclude 方向：隐藏文件可见，仅默认排除表拦，
    // 拦截在视图层 applyExcludeHiding）。
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    m_model->setRootPath(m_rootPath);

    // Seti 文件图标 + codicon 目录两态代理：树显示 proxy 的装饰角色，数据/结构仍来自 m_model。
    m_iconProxy = new FileIconProxyModel(this);
    m_iconProxy->setSourceModel(m_model);

    m_tree = new ExplorerTreeView(this);
    m_tree->setObjectName(QStringLiteral("fileExplorer.tree"));
    static_cast<FileIconProxyModel *>(m_iconProxy)->setTree(m_tree);
    m_tree->setModel(m_iconProxy);
    m_tree->setRootIndex(m_iconProxy->mapFromSource(m_model->index(m_rootPath)));
    m_tree->setHeaderHidden(true);
    m_tree->setSortingEnabled(true);
    m_tree->sortByColumn(0, Qt::AscendingOrder);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    for (int column = 1; column < m_model->columnCount(); ++column)
        m_tree->hideColumn(column);

    // 文件树右键 → explorer/context 菜单（Open With... 的入口）。
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeView::customContextMenuRequested, this, &ExplorerViewPaneContainer::onCustomContextMenu);

    // 轨道用树的 Base 底色，不用 panel 灰：否则原 14px 轨道会被看成“dock 没占满”。
    // 条宽收到 8px，handle 仍可拖动。
    const QString scrollStyle = QStringLiteral(
        "QScrollBar:vertical { background: palette(base); border: 0; margin: 0; width: 8px; }"
        "QScrollBar:horizontal { background: palette(base); border: 0; margin: 0; height: 8px; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }"
        "QScrollBar::handle:vertical { background: palette(mid); border-radius: 3px; min-height: 24px; margin: 1px; }"
        "QScrollBar::handle:horizontal { background: palette(mid); border-radius: 3px; min-width: 24px; margin: 1px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }");
    m_tree->verticalScrollBar()->setStyleSheet(scrollStyle);
    m_tree->horizontalScrollBar()->setStyleSheet(scrollStyle);

    if (m_layout)
        m_layout->addWidget(m_tree);

    connect(m_tree, &QTreeView::doubleClicked, this, [this](const QModelIndex &proxyIndex) {
        // 树显示的是图标代理，业务 index 需映射回 QFileSystemModel。
        const QModelIndex index = m_iconProxy->mapToSource(proxyIndex);
        if (!index.isValid() || m_model->isDir(index))
            return;
        openFile(m_model->filePath(index));
    });

    // 目录图标两态：展开/收起后重绘该行（folder ↔ folder-opened）。
    auto *proxy = static_cast<FileIconProxyModel *>(m_iconProxy);
    connect(m_tree, &QTreeView::expanded, proxy, [proxy](const QModelIndex &idx) { proxy->refreshIndex(idx); });
    connect(m_tree, &QTreeView::collapsed, proxy, [proxy](const QModelIndex &idx) { proxy->refreshIndex(idx); });

    // files.exclude 视图层落地：QFileSystemModel 懒加载/外部增删经 rowsInserted 陆续
    // 到达，逐批对已加载行应用排除表隐藏（含首屏已同步加载的部分）。
    connect(m_model, &QFileSystemModel::rowsInserted, this, [this](const QModelIndex &srcParent, int first, int last) {
        const QModelIndex proxyParent = m_iconProxy->mapFromSource(srcParent);
        if (!proxyParent.isValid())
            return;
        for (int r = first; r <= last; ++r)
        {
            const QModelIndex idx = proxyParent.siblingAtRow(r);
            m_tree->setRowHidden(r, proxyParent,
                                 isExcludedByDefaults(m_model->fileName(m_iconProxy->mapToSource(idx))));
        }
    });
    // QFileSystemModel 排序/动态填充会发 layoutChanged，QTreeView 重建 viewItems 时
    // 会清掉全部 row-hidden 标记——重应用（已展开的已加载层逐层覆盖）。
    connect(m_model, &QAbstractItemModel::layoutChanged, this,
            [this]() { applyExcludeHidingRecursive(m_tree->rootIndex()); });
    // 展开即兜底该层显隐（子层随后由 rowsInserted 覆盖）。
    connect(m_tree, &QTreeView::expanded, this, [this](const QModelIndex &idx) { applyExcludeHiding(idx); });
    // 模型复位（rootPathChanged 等）：hidden 标记全清，重应用。
    connect(m_model, &QAbstractItemModel::modelReset, this,
            [this]() { applyExcludeHidingRecursive(m_tree->rootIndex()); });
    // 视图内部重排（dataChanged+sortingEnabled 清 hidden 标记）后的重应用装配口。
    static_cast<ExplorerTreeView *>(m_tree)->setOnViewReset(
        [this]() { applyExcludeHidingRecursive(m_tree->rootIndex()); });
    // 重命名等改名场景（FileNameRole 变化）：重判该行显隐。
    connect(m_model, &QFileSystemModel::dataChanged, this,
            [this](const QModelIndex &tl, const QModelIndex &br, const QVector<int> &roles) {
                if (!roles.contains(QFileSystemModel::FileNameRole) && !roles.isEmpty())
                    return;
                const QModelIndex proxyParent = m_iconProxy->mapFromSource(tl.parent());
                if (!proxyParent.isValid())
                    return;
                for (int r = tl.row(); r <= br.row(); ++r)
                {
                    const QModelIndex idx = proxyParent.siblingAtRow(r);
                    m_tree->setRowHidden(r, proxyParent,
                                         isExcludedByDefaults(m_model->fileName(m_iconProxy->mapToSource(idx))));
                }
            });
    // 首屏兜底：QFileSystemModel 对本地目录可能在 setRootPath 内同步填充（早于上面
    // 的信号接线），rowsInserted 错过——对工作区 rootIndex 层显式应用一次。
    applyExcludeHiding(m_tree->rootIndex());

    // 文件树键位表（基准 fileActions.contribution.ts 键位规则）：分发器从 currentIndex
    // 求值 when 谓词 + 把聚焦资源写入 context key（命令 handler 与右键菜单共用同一通道），
    // 再按纯函数映射执行命令；未命中回落 QTreeView 默认行为。
    static_cast<ExplorerTreeView *>(m_tree)->setKeyDispatcher([this](QKeyEvent *event) {
        const QModelIndex proxyIdx = m_tree->currentIndex();
        const QModelIndex index = m_iconProxy->mapToSource(proxyIdx);
        if (!index.isValid())
            return false;
        const QFileInfo info(m_model->filePath(index));
        ExplorerKeyState state;
        state.hasFocusPath = true;
        state.isRoot = info.absoluteFilePath() == m_rootPath;
        state.isFolder = info.isDir();
        state.writable = info.isWritable();
        state.trashable = state.writable; // 与右键菜单同口径（explorerResourceMoveableToTrash）
        auto &ctx = commands::contextKeyService();
        state.cut = ctx.getValue(QStringLiteral("explorerResourceCut")).toBool();
        const QString command = explorerCommandForKey(*event, state);
        if (command.isEmpty())
            return false;
        // 聚焦资源写入 context keys（对位基准命令 handler 经 getMultiSelectedResources
        // 从列表焦点取 resource；本仓 handler 从 context key 读）。
        setFocusContextKeys(info);
        QString error;
        (void)commands::commandsRegistry().executeById(command, QVariantMap(), &error);
        return true;
    });
}

void ExplorerViewPaneContainer::applyExcludeHiding(const QModelIndex &proxyParent)
{
    if (!m_tree || !m_iconProxy)
        return;
    const int rows = m_iconProxy->rowCount(proxyParent);
    for (int r = 0; r < rows; ++r)
    {
        const QModelIndex idx = m_iconProxy->index(r, 0, proxyParent);
        const QModelIndex src = m_iconProxy->mapToSource(idx);
        m_tree->setRowHidden(r, proxyParent, isExcludedByDefaults(m_model->fileName(src)));
    }
}

void ExplorerViewPaneContainer::applyExcludeHidingRecursive(const QModelIndex &proxyParent)
{
    applyExcludeHiding(proxyParent);
    const int rows = m_iconProxy ? m_iconProxy->rowCount(proxyParent) : 0;
    for (int r = 0; r < rows; ++r)
    {
        const QModelIndex idx = m_iconProxy->index(r, 0, proxyParent);
        if (m_tree->isExpanded(idx))
            applyExcludeHidingRecursive(idx);
    }
}

void ExplorerViewPaneContainer::setFocusContextKeys(const QFileInfo &info) const
{
    const bool isFile = info.isFile();
    const bool isFolder = info.isDir();
    const bool isRoot = info.absoluteFilePath() == m_rootPath;
    const bool writable = info.isWritable();
    auto &ctx = commands::contextKeyService();
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceFocused"), info.absoluteFilePath());
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceAvailableEditorIds"), isFile);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceIsFolder"), isFolder);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceIsRoot"), isRoot);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceReadonly"), !writable);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceMoveableToTrash"), writable);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceRoot"), m_rootPath);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("resourceFocused"), info.absoluteFilePath());
}

void ExplorerViewPaneContainer::refreshTree()
{
    if (!m_tree || !m_model)
        return;
    // 记录旧展开集（绝对路径；对位基准 explorerService.refresh 的展开保持语义）。
    QSet<QString> expanded;
    const std::function<void(const QModelIndex &)> collect = [&](const QModelIndex &proxyParent) {
        for (int r = 0; r < m_iconProxy->rowCount(proxyParent); ++r)
        {
            const QModelIndex proxyIdx = m_iconProxy->index(r, 0, proxyParent);
            if (m_tree->isExpanded(proxyIdx))
                expanded.insert(m_model->filePath(m_iconProxy->mapToSource(proxyIdx)));
            collect(proxyIdx);
        }
    };
    collect(QModelIndex());

    // 整树重建（全新"模型 + 代理 + 树"对象图）：外部新增/删除的条目重新可见，
    // 与旧对象彻底解耦（模型/代理层与 E1 一致，无过滤竞态面）。
    buildTree();

    // 按旧展开集恢复 + 稳定校验。QFileSystemModel 异步加载/重排会吞掉刚恢复的
    // 展开态（展开挂 persistent index，内部 relayout 窗口内可能失效）：恢复后
    // 校验、被吞则重试，直至全树展开态稳定或超时。
    QElapsedTimer settle;
    settle.start();
    for (int pass = 0; pass < 40 && settle.elapsed() < 2000; ++pass)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        bool stable = true;
        for (const QString &path : expanded)
        {
            const QModelIndex restored = m_model->index(path);
            if (!restored.isValid())
            {
                stable = false; // 目录尚未加载完，下一轮再试
                continue;
            }
            const QModelIndex pIdx = m_iconProxy->mapFromSource(restored);
            if (!m_tree->isExpanded(pIdx))
            {
                m_tree->expand(pIdx);
                stable = false;
            }
        }
        if (stable && !expanded.isEmpty())
            break;
    }
}

void ExplorerViewPaneContainer::collapseAll()
{
    if (m_tree)
        m_tree->collapseAll();
}

void ExplorerViewPaneContainer::onCustomContextMenu(const QPoint &pos)
{
    // 对位基准 fileActions.contribution.ts：文件树右键按 explorer/context（不透明 MenuId）渲染。
    const QModelIndex proxyIndex = m_tree->indexAt(pos);
    const QModelIndex index = m_iconProxy->mapToSource(proxyIndex);
    const QString path = index.isValid() ? m_model->filePath(index) : QString();
    auto &ctx = commands::contextKeyService();
    // 绑定上下文键（对位基准 files.ts:44-55 的 Explorer*Context，逐字照抄键名）。
    // 命令的 when 与 handler 都从这些键求值：explorer.openWith 从 focused 读 path。
    const QFileInfo info(path);
    const bool isFile = info.isFile();
    const bool isFolder = info.isDir();
    const bool isRoot = path.isEmpty() || info.absoluteFilePath() == m_rootPath;
    const bool writable = !path.isEmpty() && info.isWritable();
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceFocused"), path);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceAvailableEditorIds"), isFile);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceIsFolder"), isFolder);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceIsRoot"), isRoot);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceReadonly"), !writable);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceMoveableToTrash"), writable);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceRoot"), m_rootPath);
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("resourceFocused"), path);

    // 对位基准 explorer 右键：只把 menuId + anchor 交给 IContextMenuService，
    // 菜单项由 service 经 ContextMenuMenuDelegate.transform 从 IMenuService 取——
    // explorer 不自己 createMenu 塞 actions（那是对基准机制的偏离）。
    // 服务经 DI 取（对基准服务注入），不是进程级访问器。
    auto *services = m_workbench.services();
    auto *ctxMenuSvc = services ? services->accessor().get(Extensions::ContextMenuService) : nullptr;

    struct ExplorerDelegate final : IContextMenuMenuDelegate
    {
        QPoint screenPos;
        QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
        QString menuId() const override { return MenuId::explorerContext(); }
    } delegate;
    delegate.screenPos = m_tree->viewport()->mapToGlobal(pos);
    if (ctxMenuSvc)
        ctxMenuSvc->showContextMenu(delegate);
}

bool ExplorerViewPaneContainer::openFile(const QString &path)
{
    const QFileInfo info(path);
    if (!info.isFile())
        return false;

    const QMimeType mime = QMimeDatabase().mimeTypeForFile(info, QMimeDatabase::MatchDefault);
    const IResourceEditorInput ref{info.absoluteFilePath(), mime.name(), info.fileName()};

    auto *editors = m_workbench.editorService();
    if (!editors)
    {
        m_workbench.appendMessage(QStringLiteral("warn"), QStringLiteral("file-explorer"),
                                  QStringLiteral("编辑器服务不可用，无法打开：%1").arg(ref.resource), ref.resource);
        return false;
    }

    const QString viewType = editors->editorViewTypeFor(ref);

    if (viewType.isEmpty())
    {
        m_workbench.appendMessage(QStringLiteral("warn"), QStringLiteral("file-explorer"),
                                  QStringLiteral("没有可用的编辑器（mime=%1）：%2").arg(ref.mime, ref.resource),
                                  ref.resource);
        return false;
    }

    if (!editors->openEditor(viewType, ref))
    {
        m_workbench.appendMessage(QStringLiteral("warn"), QStringLiteral("file-explorer"),
                                  QStringLiteral("编辑器打开失败（viewType=%1）：%2").arg(viewType, ref.resource),
                                  ref.resource);
        return false;
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench::files
