#include "explorerIndentGuides.h"
#include "platform/notification/common/notification.h"
#include "explorerViewlet.h"
#include "explorerFileContrib.h"

#include "workbench.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/common/editor/editorInput.h"
// 右键菜单宿主 + menuId 渲染（explorer/context）。
#include "platform/actions/common/actions.h" // MenuId（基准 actions.ts 同文件）
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/common/contextView.h" // IContextMenuMenuDelegate
#include "platform/contextview/browser/contextMenuService.h"

#include "workbench/services/themes/browser/workbenchThemeService.h"

#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QIdentityProxyModel>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPainter>

#include <vector>
#include <QTreeView>
#include <QVBoxLayout>
#include <QScrollBar>

namespace nextpilot::plotscope::workbench::files {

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
};

// 文件树 Seti 图标（对位 VSCode getIconClasses → fileIconTheme 的 DecorationRole）：
// QFileSystemModel 的原生 DecorationRole 走系统主题图标，不认 Seti；用 identity 代理只覆盖
// 第 0 列的 DecorationRole，从 WorkbenchThemeService::fileIconFor 取 Seti 彩色图标（纯路径口径，
// 与基准无 languageService 时一致）。目录不套文件图标，保留 QFileSystemModel 的目录图标。
// 主题切换：fileIconFor 按 activeTheme 选 light/dark 资源，themeChanged 时发 dataChanged 让树重绘。
class FileIconProxyModel final : public QIdentityProxyModel
{
public:
    explicit FileIconProxyModel(QObject *parent = nullptr) : QIdentityProxyModel(parent) {}

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override
    {
        if (role == Qt::DecorationRole && index.isValid() && index.column() == 0)
        {
            const auto *fs = qobject_cast<const QFileSystemModel *>(sourceModel());
            if (fs && !fs->isDir(index))
                return WorkbenchThemeService::fileIconFor(fs->filePath(index));
        }
        return QIdentityProxyModel::data(index, role);
    }

    void refreshIcons()
    {
        if (rowCount() > 0)
            Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DecorationRole});
    }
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

    m_model = new QFileSystemModel(this);
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_model->setRootPath(m_rootPath);

    // Seti 文件图标代理：树显示 proxy 的装饰角色（彩色文件图标），数据/结构仍来自 m_model。
    m_iconProxy = new FileIconProxyModel(this);
    m_iconProxy->setSourceModel(m_model);

    m_tree = new ExplorerTreeView(this);
    m_tree->setObjectName(QStringLiteral("fileExplorer.tree"));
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

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_tree);

    connect(m_tree, &QTreeView::doubleClicked, this, [this](const QModelIndex &proxyIndex) {
        // 树显示的是 Seti 图标代理，业务 index 需映射回 QFileSystemModel。
        const QModelIndex index = m_iconProxy->mapToSource(proxyIndex);
        if (!index.isValid() || m_model->isDir(index))
            return;
        openFile(m_model->filePath(index));
    });

    // 换肤时 Seti 图标在 light/dark 资源间切换（对位基准文件图标主题跟随 color theme）。
    if (auto *theme = m_workbench.themeManager())
        connect(theme, &WorkbenchThemeService::themeChanged, this,
                [this]() { static_cast<FileIconProxyModel *>(m_iconProxy)->refreshIcons(); });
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
