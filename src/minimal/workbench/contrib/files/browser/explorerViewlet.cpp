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
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <vector>
#include <QTreeView>
#include <QVBoxLayout>
#include <QScrollBar>

namespace nextpilot::plotscope::workbench::files {

namespace {

// 文件树缩进参考线（对位 VSCode vs/base/browser/ui/tree/abstractTree.ts 的
// IndentGuidesRenderer，renderIndentGuides 默认 onHover）：
// - 悬停才显：只亮悬停路径穿过的缩进列，离开即消失（mouse tracking + 全视口重绘）；
// - 贯通：列 i 在行 R 上亮，当且仅当 R 深度 > i 且 R 在深度 i+1 的祖先节点在悬停路径上
//   ——同列贯通过同块的所有行（含兄弟行），不是只在链上几行里断续；
// - 1px 细线：cosmetic pen，1 物理像素（不随 DPI 缩放变粗），颜色取主题 token
//   tree.indentGuidesStroke（与 VSCode 同 token，不引入自造色）；
// - 不遮挡折叠：路径行往子层的连接段在 twistie（展开箭头）处上下断开。
// 段的几何裁决在 explorerIndentGuides.h（纯函数），本类做列筛选、level→x 映射与落笔。
class ExplorerTreeView final : public QTreeView
{
public:
    explicit ExplorerTreeView(QWidget *parent = nullptr) : QTreeView(parent)
    {
        // onHover 需要无按键也收到 move 事件，否则导引线只有按下时才亮。
        setMouseTracking(true);
    }

protected:
    void drawBranches(QPainter *painter, const QRect &rect, const QModelIndex &index) const override
    {
        QTreeView::drawBranches(painter, rect, index);
        if (!index.isValid() || !m_hoverIndex.isValid())
            return;

        // 行可见层级（与 QTreeView branch 几何同口径，从 rootIndex 起算）。
        // 根层不画（VSCode 不给根层 guide）；悬停在根层时全树无线。
        const QModelIndex root = rootIndex();
        const int depth = explorerViewDepth(index, root);
        const int hoverDepth = explorerViewDepth(m_hoverIndex, root);
        if (depth <= 0 || hoverDepth <= 0)
            return;

        // 悬停路径（悬停行及其全部祖先）。
        const std::vector<QPersistentModelIndex> hoveredPath = [&] {
            std::vector<QPersistentModelIndex> path;
            for (QModelIndex p = m_hoverIndex; p.isValid(); p = p.parent())
                path.push_back(p);
            return path;
        }();
        const auto onPath = [&hoveredPath](const QModelIndex &idx) {
            return std::any_of(hoveredPath.begin(), hoveredPath.end(),
                               [&idx](const QPersistentModelIndex &p) { return p == idx; });
        };

        // 列筛选：level i 的归属节点 = 本行在深度 i+1 的祖先，在悬停路径上才亮。
        std::vector<int> levels;
        QModelIndex owner = index;
        for (int level = depth - 1; level >= 0; --level)
        {
            if (onPath(owner))
                levels.push_back(level);
            owner = owner.parent();
            if (!owner.isValid())
                break;
        }
        // 连接段：本行在路径上且悬停行更深 → 从本行往子层引线（twistie 处断开）。
        const int connectingLevel = (onPath(index) && depth < hoverDepth) ? depth : -1;
        if (levels.empty() && connectingLevel < 0)
            return;

        const auto segments = explorerGuideSegments(levels, connectingLevel, rect.height());
        const QColor guide = WorkbenchThemeService::themeColor(QStringLiteral("tree.indentGuidesStroke"));
        if (!guide.isValid())
            return;

        painter->save();
        QPen pen(guide);
        pen.setWidth(1);
        pen.setCosmetic(true); // 1 物理像素：高 DPI 下不放大，对位 VSCode 细线
        painter->setPen(pen);
        // rect 覆盖该 item 的全部祖先缩进列；level L 的竖线画在第 L 列中心。
        const int indent = indentation();
        for (const auto &segment : segments)
        {
            const int gx = rect.left() + segment.level * indent + indent / 2;
            if (gx >= rect.right())
                break;
            painter->drawLine(gx, rect.top() + segment.top, gx, rect.top() + segment.bottom);
        }
        painter->restore();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        QTreeView::mouseMoveEvent(event);
        const QModelIndex hovered = indexAt(event->position().toPoint());
        if (m_hoverIndex == hovered)
            return;
        m_hoverIndex = hovered;
        // 导引线跨行连续，悬停行变化时相邻行都要重画。
        viewport()->update();
    }

    void leaveEvent(QEvent *event) override
    {
        QTreeView::leaveEvent(event);
        if (m_hoverIndex.isValid())
        {
            m_hoverIndex = QPersistentModelIndex();
            viewport()->update();
        }
    }

private:
    // 悬停行（QPersistentModelIndex：悬停期间树刷新也不失效）。
    QPersistentModelIndex m_hoverIndex;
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
