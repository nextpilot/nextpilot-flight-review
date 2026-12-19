#include "platform/notification/common/notification.h"
#include "explorerViewlet.h"
#include "explorerFileContrib.h"
#include "files.contribution.h"                // files.exclude 默认表决策纯函数（对位 files.contribution.ts）
#include "platform/files/common/fileService.h" // copyRecursive（对位 fileService.ts copy 的递归语义）
#include "fileActions.h"                       // 粘贴/拖拽目标裁决与增量命名（对位 fileActions.ts）
#include "fileActions.contribution.h"          // 键位表纯函数（对位 fileActions.contribution.ts 键位规则）

#include "workbench.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/common/editor/editorInput.h"
// 右键菜单宿主 + menuId 渲染（explorer/context / openEditorsContext）。
#include "platform/actions/common/actions.h" // MenuId（基准 actions.ts 同文件）
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuMenuDelegate
#include "platform/contextview/browser/contextMenuService.h"

#include "workbench/services/themes/browser/workbenchThemeService.h"
// OPEN EDITORS 数据源（对位基准 IEditorService.getEditors + EditorPart 组模型）。
#include "workbench/browser/parts/editor/editorPart.h"
#include "workbench/common/editor/editorGroupModel.h"
// explorer.* 配置读回。
#include "platform/configuration/common/configurationService.h"
#include "base/common/lifecycle.h"
// 拖放确认对话框（对位基准 confirmDragAndDrop 的内置确认；配置化在排除项）。
#include "platform/dialogs/common/dialogs.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIdentityProxyModel>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QSet>
#include <QStackedLayout>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <vector>
#include <QTreeView>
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
// - 与 twistie 同列、纵向避开三角形：guide 画在缩进列**中心**（即 chevron 所在列）；
//   本行自己的 twistie 在最内层（level == depth-1）且行有子时，该层 guide 从
//   chevron **下缘**起画（不与图标重叠），其余层整行贯通。
// 几何裁决（depth 口径 / guide 归属）在 explorerIndentGuides.h 纯函数，可单测。
//
// twistie 由 Qt PE_IndicatorBranch 三角形改为基准 codicon chevron 形态
// （chevron-right 折叠 / chevron-down 展开，主题前景色描边）。缩进几何与参考线
// 完全不变：chevron 仍画在缩进列中心（twistieX = indent/2），guide 避让口径同旧三角形。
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
        // twistie 不再走基类 PE_IndicatorBranch（Qt 三角形），改画基准 chevron 形态；
        // 行背景/边框等其余职责仍由基类承担（先画基类分支区域，再覆盖 chevron）。
        QTreeView::drawBranches(painter, rect, index);
        if (!index.isValid())
            return;

        const QColor fg = WorkbenchThemeService::themeColor(QStringLiteral("foreground"));
        if (!fg.isValid())
            return;

        // chevron 画在缩进列中心（与参考线同列；对位基准 twistie 位置）。
        const int indent = indentation();
        const int twistieX = indent / 2;
        const int cx = rect.left() + twistieX;
        const int cy = rect.center().y();
        if (model()->hasChildren(index))
        {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            QPen pen(fg);
            pen.setWidthF(1.4);
            painter->setPen(pen);
            // 9px 形态：折叠加号即（基准 codicon chevron-right：指向右）；
            // 展开向下（codicon chevron-down）。线段端点内收 0.5px 避免裁切。
            if (isExpanded(index))
            {
                painter->drawLine(cx - 3, cy - 1, cx, cy + 2);
                painter->drawLine(cx, cy + 2, cx + 3, cy - 1);
            }
            else
            {
                painter->drawLine(cx - 1, cy - 3, cx + 2, cy);
                painter->drawLine(cx + 2, cy, cx - 1, cy + 3);
            }
            painter->restore();
        }

        // 基准 onHover：不悬停全隐；悬停中每行画 depth 条 guide（根层行 depth=0 无 guide）。
        if (!m_hoverActive)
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
        // rect 覆盖该行的全部祖先缩进列；第 level 条 guide 画在列中心（与 chevron 同列）。
        const bool ownTwistie = model()->hasChildren(index); // 本行最内层格是否显示 chevron
        const int twistieBottom = rect.center().y() + 5;     // 居中 9px 图标的下缘 + 1px 间隙
        for (int level = 0; level < depth; ++level)
        {
            const int gx = rect.left() + level * indent + twistieX;
            if (gx > rect.right())
                break;
            // 本行自己的 twistie（level == depth-1 且有子）：guide 从 chevron 下缘起画；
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
        if (m_onViewReset)
            m_onViewReset();
        QTreeView::paintEvent(event);
    }

    // ---- 拖拽 ----
    // 不走 QAbstractItemView 默认 drop（QFileSystemModel::dropMimeData 会静默移动，
    // 无确认/无增量命名/不防自包含）：drag 链路整体接管，落点交给容器 handleDropAt
    // （目标判定 findValidDropTarget + 确认 + 移动/复制/导入语义）。
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasUrls())
            event->acceptProposedAction();
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData()->hasUrls())
            event->acceptProposedAction();
    }

    void dropEvent(QDropEvent *event) override
    {
        QStringList paths;
        for (const QUrl &url : event->mimeData()->urls())
            if (!url.toLocalFile().isEmpty())
                paths << url.toLocalFile();
        if (paths.isEmpty() || !m_onDrop)
            return;
        // drop 目标行：命中行 = 该行路径；空白处 = 树根（对位基准 drop 语义）。
        const QModelIndex proxyTarget = indexAt(event->pos());
        const QString targetPath = m_pathForIndex && proxyTarget.isValid() ? m_pathForIndex(proxyTarget) : QString();
        const bool copy = event->modifiers() & Qt::ControlModifier;
        const bool fromExternal = event->source() != this;
        if (m_onDrop(paths, targetPath, copy, fromExternal))
            event->acceptProposedAction();
    }

public:
    // drop 落点回调：paths = 拖拽源绝对路径，targetPath = drop 命中行路径（空 = 树根），
    // copy = Ctrl 拖复制，fromExternal = 外部拖入。返回 true 表示已处理。
    void setDropHandler(std::function<bool(const QStringList &, const QString &, bool, bool)> onDrop)
    {
        m_onDrop = std::move(onDrop);
    }
    // 代理行 → 源文件路径（容器注入：树显示的是图标代理）。
    void setPathForIndex(std::function<QString(const QModelIndex &)> pathForIndex)
    {
        m_pathForIndex = std::move(pathForIndex);
    }
    // 程序化 inline 编辑入口（QAbstractItemView::edit 为 protected，且 Qt 会用
    // (editTriggers & trigger) 做门禁——NoEditTriggers 下必须临时放开再恢复，
    // 否则 rename/newFile/newFolder 的行内编辑一律起不来）。
    bool editIndex(const QModelIndex &index)
    {
        const QAbstractItemView::EditTriggers saved = editTriggers();
        setEditTriggers(QAbstractItemView::AllEditTriggers);
        const bool ok = edit(index, QAbstractItemView::AllEditTriggers, nullptr);
        setEditTriggers(saved);
        return ok;
    }
    // 滚动取消等外部触发的编辑器关闭（closeEditor 为 protected；子类代为调用）。
    void cancelEdit(QWidget *editor) { closeEditor(editor, QAbstractItemDelegate::RevertModelCache); }

private:
    std::function<bool(const QStringList &, const QString &, bool, bool)> m_onDrop;
    std::function<QString(const QModelIndex &)> m_pathForIndex;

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
// 过滤改在视图层 setRowHidden，代理层保持恒等。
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

// 行高 22px 委托 + 树内 inline 编辑器 ----
// 对位基准 ExplorerDelegate（explorerView.ts 的 22px list row）与 InlineEditInputBox
// （explorerViewer.ts inline 编辑：左侧文件图标 + 行编辑器、默认选中 basename、
// Enter 提交 / Escape 取消、输入即换图标）。编辑器承载用 QStyledItemDelegate 标准链路：
// QAbstractItemView 自带 Enter→commitData / Escape→closeEditor(revert) 事件过滤，
// 滚动取消由容器挂滚动条钩子调 closeEditor（见容器 cancelInlineEdit）。
class ExplorerItemDelegate final : public QStyledItemDelegate
{
public:
    explicit ExplorerItemDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    // 行高 22px（对位基准 explorer list row 高度；目录/文件同高）。
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QSize base = QStyledItemDelegate::sizeHint(option, index);
        return QSize(base.width(), 22);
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

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_layout = layout;

    // 堆叠层承载树与空态占位（对位基准 emptyView 与 files 视图互斥切换）。
    // page0 = OPEN EDITORS 子视图 + 文件树；page1 = EmptyView。m_layout 指向 page0 的
    // 布局（buildTree 装树用，refreshTree 重建后仍落在原位置）。
    auto *stackHost = new QWidget(this);
    m_stack = new QStackedLayout(stackHost);
    m_stack->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(stackHost);

    auto *filesPage = new QWidget(stackHost);
    auto *filesLay = new QVBoxLayout(filesPage);
    filesLay->setContentsMargins(0, 0, 0, 0);
    filesLay->setSpacing(0);
    m_layout = filesLay;

    buildOpenEditors();
    filesLay->addWidget(m_openEditorsPane, 0); // OPEN EDITORS 固定高，不参与拉伸
    buildTree();                               // buildTree 内 addWidget(m_tree, 1)：树占满剩余空间
    m_stack->addWidget(filesPage);

    // page1 = EmptyView（基准 emptyView.ts："No Folder Opened" + New File/Folder 按钮）。
    m_emptyView = new QWidget(stackHost);
    auto *emptyLay = new QVBoxLayout(m_emptyView);
    emptyLay->setContentsMargins(20, 20, 20, 20);
    emptyLay->setSpacing(12);
    emptyLay->addStretch(1);
    auto *hint = new QLabel(QStringLiteral("No Folder Opened"), m_emptyView);
    hint->setObjectName(QStringLiteral("explorer.emptyView.hint"));
    hint->setAlignment(Qt::AlignCenter);
    emptyLay->addWidget(hint);
    auto *btns = new QHBoxLayout();
    btns->setSpacing(8);
    btns->addStretch(1);
    auto *newFileBtn = new QPushButton(QStringLiteral("New File..."), m_emptyView);
    newFileBtn->setObjectName(QStringLiteral("explorer.emptyView.newFile"));
    connect(newFileBtn, &QPushButton::clicked, this,
            [this]() { runEmptyViewCommand(QString::fromLatin1(NEW_FILE_COMMAND_ID)); });
    auto *newFolderBtn = new QPushButton(QStringLiteral("New Folder..."), m_emptyView);
    newFolderBtn->setObjectName(QStringLiteral("explorer.emptyView.newFolder"));
    connect(newFolderBtn, &QPushButton::clicked, this,
            [this]() { runEmptyViewCommand(QString::fromLatin1(NEW_FOLDER_COMMAND_ID)); });
    btns->addWidget(newFileBtn);
    btns->addWidget(newFolderBtn);
    btns->addStretch(1);
    emptyLay->addLayout(btns);
    emptyLay->addStretch(1);
    m_stack->addWidget(m_emptyView);
    m_stack->setCurrentWidget(filesPage);
    // EmptyView 建好后按当前模型行数判空（ctor 内 buildTree 的 updateEmptyState
    // 早于本页创建，是空跑；空目录不触发模型信号，必须在此显式补判）。
    updateEmptyState();

    // 空态同步：根层可见行数 = 0 时落 EmptyView（排除行不计数；对位"树空"口径）。
    connect(m_model, &QFileSystemModel::rowsInserted, this, [this]() { updateEmptyState(); });
    connect(m_model, &QAbstractItemModel::modelReset, this, [this]() { updateEmptyState(); });
    connect(m_model, &QAbstractItemModel::layoutChanged, this, [this]() { updateEmptyState(); });

    // 换肤时 Seti 文件图标与目录 codicon 都重取（对位基准文件图标主题跟随 color theme）。
    if (auto *theme = m_workbench.themeManager())
        connect(theme, &WorkbenchThemeService::themeChanged, this,
                [this]() { static_cast<FileIconProxyModel *>(m_iconProxy)->refreshIcons(); });

    // explorer.* / files.exclude 变化 → 重应用显隐 + 刷新 OPEN EDITORS。
    if (auto *services = m_workbench.services())
    {
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            m_configSubscription = config->onDidChangeConfiguration([this](const IConfigurationChangeEvent &) {
                applyExcludeHidingRecursive(m_tree ? m_tree->rootIndex() : QModelIndex());
                refreshOpenEditors();
            });
        }
    }

    // OPEN EDITORS 列表同步。组模型订阅在 refreshOpenEditors 内按需补齐
    // （EditorPart 可能晚于本视图构造）；首轮刷新推迟到事件循环（此时部件树就绪）。
    QTimer::singleShot(0, this, [this]() { refreshOpenEditors(); });

    // 活动实例登记：refresh/collapse 命令经 activeExplorerView() 读回。
    setActiveExplorerView(this);
}

ExplorerViewPaneContainer::~ExplorerViewPaneContainer()
{
    if (activeExplorerView() == this)
        setActiveExplorerView(nullptr);
    // 退订句柄的撤销动作在 dispose() 里（LambdaDisposable），unique_ptr 析构只 delete 不退订。
    // config 服务与组模型都比本视图长寿，误留捕获裸 this 的 listener 会 UAF。
    if (m_configSubscription)
        m_configSubscription->dispose();
    for (auto &sub : m_groupModelSubscriptions)
        if (sub)
            sub->dispose();
    m_groupModelSubscriptions.clear();
}

// explorer.* 配置读回（合并值；默认值来自 explorerFileContrib 的 schema 注册）。
bool ExplorerViewPaneContainer::settingBool(const QString &key, bool fallback) const
{
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonValue v = config->getValue(key);
            return v.isBool() ? v.toBool() : fallback;
        }
    return fallback;
}

QString ExplorerViewPaneContainer::settingString(const QString &key, const QString &fallback) const
{
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonValue v = config->getValue(key);
            return v.isString() ? v.toString() : fallback;
        }
    return fallback;
}

int ExplorerViewPaneContainer::settingInt(const QString &key, int fallback) const
{
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonValue v = config->getValue(key);
            return v.isDouble() ? int(v.toDouble()) : fallback;
        }
    return fallback;
}

// 构建"模型 + 代理 + 树"对象图并装入布局。初始化与 refreshTree 共用：refresh 走
// 整树重建（全新对象图），模型/代理层固定为 QFileSystemModel 加无过滤的
// identity 代理；过滤在视图层 applyExcludeHiding 落地。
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
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers); // inline 编辑只经命令入口
    // 多选（基准 files explorer = openUIImage Tree 支持多选参与删除/剪切）。
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    // 拖拽（树内拖=移动、Ctrl 拖=复制；外部拖入=导入；行为在视图子类 + 容器 handleDrop）。
    // explorer.enableDragAndDrop 消费（默认 true；false 关闭树内拖拽入口）。
    const bool dndEnabled = settingBool(QStringLiteral("explorer.enableDragAndDrop"), true);
    m_tree->setDragEnabled(dndEnabled);
    m_tree->setAcceptDrops(dndEnabled);
    m_tree->setDragDropMode(dndEnabled ? QAbstractItemView::DragDrop : QAbstractItemView::NoDragDrop);
    m_tree->setDefaultDropAction(Qt::MoveAction);
    for (int column = 1; column < m_model->columnCount(); ++column)
        m_tree->hideColumn(column);

    // 22px 行高委托 + inline 编辑（rename/newFile/newFolder 全走树内编辑）。
    auto *delegate = new ExplorerItemDelegate(m_tree);
    m_delegate = delegate;
    m_tree->setItemDelegate(delegate);

    // 文件树右键 → explorer/context 菜单（Open With... 的入口）。
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeView::customContextMenuRequested, this, &ExplorerViewPaneContainer::onCustomContextMenu);

    // 拖拽落点接线（ExplorerTreeView::dropEvent → handleDropAt：目标判定 +
    // 确认 + 移动/复制/导入语义全在容器，视图子类只做 mime/命中行转译）。
    auto *treeView = static_cast<ExplorerTreeView *>(m_tree);
    treeView->setPathForIndex([this](const QModelIndex &proxyIndex) {
        const QModelIndex src = m_iconProxy->mapToSource(proxyIndex);
        return src.isValid() ? m_model->filePath(src) : QString();
    });
    treeView->setDropHandler([this](const QStringList &paths, const QString &targetPath, bool copy, bool external) {
        return handleDropAt(paths, targetPath, copy, external);
    });

    // 滚动取消 inline 编辑（对位基准 InlineEditInputBox 的 scroll-cancel 口径：
    // 视口滚动即取消，不提交）。
    connect(m_tree->verticalScrollBar(), &QScrollBar::valueChanged, this, [this]() {
        if (m_inlineMode != InlineMode::None)
            cancelInlineEdit();
    });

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

    // 对位基准：树占满子视图剩余空间。page0 布局 =
    // OPEN EDITORS（固定高）+ 树（stretch 1）；树必须进布局，否则沦为
    // 无布局的自由子 widget，只露一行。
    if (m_layout)
        m_layout->addWidget(m_tree, 1);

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
    connect(m_model, &QFileSystemModel::rowsInserted, this, [this](const QModelIndex &srcParent, int, int) {
        // 统一走 applyExcludeHiding（默认表 + 用户 files.exclude）。
        const QModelIndex proxyParent = m_iconProxy->mapFromSource(srcParent);
        if (!proxyParent.isValid())
            return;
        applyExcludeHiding(proxyParent);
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
    static_cast<ExplorerTreeView *>(m_tree)->setOnViewReset([this]() {
        applyExcludeHidingRecursive(m_tree->rootIndex());
        updateEmptyState(); // 根层显隐变化会影响"树空"判定
    });
    // 重命名等改名场景（FileNameRole 变化）：重判该行显隐。
    connect(m_model, &QFileSystemModel::dataChanged, this,
            [this](const QModelIndex &tl, const QModelIndex &br, const QVector<int> &roles) {
                if (!roles.contains(QFileSystemModel::FileNameRole) && !roles.isEmpty())
                    return;
                // 统一走 applyExcludeHiding（默认表 + 用户 files.exclude）。
                const QModelIndex proxyParent = m_iconProxy->mapFromSource(tl.parent());
                if (!proxyParent.isValid())
                    return;
                applyExcludeHiding(proxyParent);
            });
    // 首屏兜底：QFileSystemModel 对本地目录可能在 setRootPath 内同步填充（早于上面
    // 的信号接线），rowsInserted 错过——对工作区 rootIndex 层显式应用一次。
    applyExcludeHiding(m_tree->rootIndex());
    // 空态判定与建树同步（0 行 → EmptyView；guard 内部 nullptr）。
    updateEmptyState();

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
        // 聚焦资源 + 多选集写入 context keys（对位基准命令 handler 经 getMultiSelectedResources
        // 从列表焦点取 resource；本仓 handler 从 context key 读）。
        setFocusContextKeys(info);
        setSelectionContextKeys();
        QString error;
        (void)commands::commandsRegistry().executeById(command, QVariantMap(), &error);
        return true;
    });
}

void ExplorerViewPaneContainer::applyExcludeHiding(const QModelIndex &proxyParent)
{
    if (!m_tree || !m_iconProxy)
        return;
    // 默认表 + 用户 files.exclude 逐键合并（对位基准 object 配置的跨层
    // 逐键合并：用户键覆盖默认键，值为 false 的键 = 反排除）。
    QStringList extra = defaultFilesExcludePatterns();
    QStringList negated;
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonObject obj = config->getValue(QStringLiteral("files.exclude")).toObject();
            for (auto it = obj.constBegin(); it != obj.constEnd(); ++it)
            {
                if (it.value().toBool())
                {
                    if (!extra.contains(it.key()))
                        extra << it.key();
                    negated.removeAll(it.key());
                }
                else
                {
                    extra.removeAll(it.key());
                    negated << it.key();
                }
            }
        }
    const int rows = m_iconProxy->rowCount(proxyParent);
    for (int r = 0; r < rows; ++r)
    {
        const QModelIndex idx = m_iconProxy->index(r, 0, proxyParent);
        const QModelIndex src = m_iconProxy->mapToSource(idx);
        const bool shouldHide = isExcludedByName(m_model->fileName(src), extra, negated);
        // QTreeView::setRowHidden 即使传入值与当前状态相同，也会 viewport->update()；
        // 而 paintEvent 的兜底重应用每次绘制都会走到这里。无条件调用会形成
        // paint -> setRowHidden -> update -> paint 的自激循环，主线程满载、UI 无响应。
        // 仅在状态真正变化时才设置：稳态零副作用，循环自然终止。
        if (m_tree->isRowHidden(r, proxyParent) != shouldHide)
            m_tree->setRowHidden(r, proxyParent, shouldHide);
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

// ---- 多选 ----

QStringList ExplorerViewPaneContainer::selectedPaths() const
{
    QStringList paths;
    if (!m_tree || !m_tree->selectionModel())
        return paths;
    for (const QModelIndex &proxyIdx : m_tree->selectionModel()->selectedRows(0))
    {
        const QModelIndex src = m_iconProxy ? m_iconProxy->mapToSource(proxyIdx) : QModelIndex();
        if (src.isValid())
            paths << m_model->filePath(src);
    }
    return paths;
}

void ExplorerViewPaneContainer::setSelectionContextKeys() const
{
    // 对位基准 getMultiSelectedResources：多选集参与删除/剪切/粘贴；单选时仍写
    // 既有单键。handler 读 explorerResourceMultiSelection
    // （QVariantList<QString>），空 = 按单键走。
    const QStringList paths = selectedPaths();
    auto &ctx = commands::contextKeyService();
    QVariantList list;
    for (const QString &p : paths)
        list << p;
    ctx.set(commands::ContextKeyScope::View, QStringLiteral("explorerResourceMultiSelection"), list);
}

// ---- EmptyView 空态占位 ----

void ExplorerViewPaneContainer::updateEmptyState()
{
    // guard 含 m_emptyView：buildTree 内部首调（727 行）时 EmptyView 页尚未创建，
    // 空跑 setCurrentWidget(nullptr) 会污染 smoke 测试的 warning 计数。
    if (!m_stack || !m_tree || !m_iconProxy || !m_emptyView)
        return;
    // 空态 = 工作区根未打开，或根层可见行数 = 0（排除表命中的行不计数，对位"树空"）。
    int visible = 0;
    const QModelIndex root = m_tree->rootIndex();
    const int rows = m_iconProxy->rowCount(root);
    for (int r = 0; r < rows; ++r)
        if (!m_tree->isRowHidden(r, root))
            ++visible;
    const bool empty = visible == 0;
    m_stack->setCurrentWidget(empty ? m_emptyView : static_cast<QWidget *>(m_stack->widget(0)));
}

bool ExplorerViewPaneContainer::isEmptyState() const
{
    return m_stack && m_emptyView && m_stack->currentWidget() == m_emptyView;
}

void ExplorerViewPaneContainer::runEmptyViewCommand(const QString &commandId)
{
    // 以树根为聚焦资源执行（对位基准 EmptyView 按钮直呼 NEW_FILE/NEW_FOLDER 命令；
    // 本仓命令 handler 从 explorerResourceFocused 解析目标目录）。
    const QFileInfo rootInfo(m_rootPath);
    if (rootInfo.isDir())
        setFocusContextKeys(rootInfo);
    QString error;
    (void)commands::commandsRegistry().executeById(commandId, QVariantMap(), &error);
}

// ---- OPEN EDITORS 子视图 ----

void ExplorerViewPaneContainer::buildOpenEditors()
{
    // 对位基准 OpenEditorsView：标题条（开合）+ 列表。默认隐藏（基准
    // explorer.openEditors.hidden，本仓以标题条点击开合承载）。
    m_openEditorsPane = new QWidget(this);
    auto *lay = new QVBoxLayout(m_openEditorsPane);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    auto *header = new QToolButton(m_openEditorsPane);
    header->setObjectName(QStringLiteral("openEditors.header"));
    header->setText(QStringLiteral("OPEN EDITORS"));
    header->setToolButtonStyle(Qt::ToolButtonTextOnly);
    header->setAutoRaise(true);
    header->setCheckable(true);
    header->setChecked(false);
    lay->addWidget(header);
    m_openEditorsList = new QListWidget(m_openEditorsPane);
    m_openEditorsList->setObjectName(QStringLiteral("openEditors.list"));
    m_openEditorsList->setContextMenuPolicy(Qt::CustomContextMenu);
    m_openEditorsList->hide();
    lay->addWidget(m_openEditorsList);
    connect(header, &QToolButton::toggled, m_openEditorsList, [this](bool visible) {
        m_openEditorsList->setVisible(visible);
        if (visible)
            refreshOpenEditors(); // 展开时同步一次（对位基准 OpenEditorsView 的懒刷新）
    });
    connect(m_openEditorsList, &QListWidget::customContextMenuRequested, this,
            &ExplorerViewPaneContainer::onOpenEditorsContextMenu);
    connect(m_openEditorsList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *) { activateOpenEditor(m_openEditorsList->currentRow()); });
    connect(m_openEditorsList, &QListWidget::itemPressed, this, [this](QListWidgetItem *item) {
        // 中键关闭（对位基准 OpenEditorsView 的 middle click close）。
        if (QApplication::mouseButtons() & Qt::MiddleButton)
            closeOpenEditor(m_openEditorsList->row(item));
    });
}

void ExplorerViewPaneContainer::refreshOpenEditors()
{
    if (!m_openEditorsList)
        return;
    auto *part = m_workbench.editorPart();
    if (!part)
        return;

    // 订阅补齐：EditorPart 可能晚于本视图构造（build 阶段顺序），构造期订阅可能
    // 落空——每次刷新时对新出现的组模型补订（对位基准 onDidEditorsChange 的组级事件）。
    for (int g = 0; g < part->groupCount(); ++g)
    {
        auto *model = part->groupModel(g);
        if (!model || m_groupModelSubscribed.contains(model))
            continue;
        m_groupModelSubscribed.insert(model);
        m_groupModelSubscriptions.push_back(
            model->onDidModelChange([this](const IGroupModelChangeEvent &) { refreshOpenEditors(); }));
    }

    // 数据源（对位基准 IEditorService.getEditors + EditorGroupView.model）：
    // 逐组读组模型编辑器（顺序 = 页签顺序），dirty/active 从组模型读。
    m_openEditorRows.clear();
    const int groups = part->groupCount();
    const int activeGroup = part->activeGroupIndex();
    for (int g = 0; g < groups; ++g)
    {
        const auto *model = part->groupModel(g);
        if (!model)
            continue;
        const std::vector<EditorInputPtr> editors = model->getEditors(EditorsOrder::Sequential);
        const EditorInputPtr activeEditor = model->activeEditor();
        for (const EditorInputPtr &input : editors)
        {
            if (!input)
                continue;
            OpenEditorRow row;
            const IResourceEditorInput res = input->resource();
            row.title = input->getName();
            // 基准 EditorInput::getName 默认形态（typeId 空的输入）是 "Editor "——
            // 资源型输入回退文件名（OPEN EDITORS 列表展示语义；input typeId 缺口
            // 由既有输入类承接，不在本单元触碰面）。
            if (row.title.trimmed() == QStringLiteral("Editor"))
                row.title = QFileInfo(res.resource).fileName();
            row.dirty = input->isDirty();
            row.active = (g == activeGroup && input == activeEditor);
            row.resource = res.resource;
            row.mime = res.mime;
            row.viewType =
                m_workbench.editorService() ? m_workbench.editorService()->editorViewTypeFor(res) : QString();
            m_openEditorRows << row;
        }
    }

    // explorer.openEditors.sortOrder（基准 3 枚举；默认 editorOrder = 组顺序）。
    const QString sortOrder =
        settingString(QStringLiteral("explorer.openEditors.sortOrder"), QStringLiteral("editorOrder"));
    if (sortOrder == QStringLiteral("alphabetical"))
        std::sort(m_openEditorRows.begin(), m_openEditorRows.end(),
                  [](const OpenEditorRow &a, const OpenEditorRow &b) { return a.title < b.title; });
    else if (sortOrder == QStringLiteral("fullPath"))
        std::sort(m_openEditorRows.begin(), m_openEditorRows.end(),
                  [](const OpenEditorRow &a, const OpenEditorRow &b) { return a.resource < b.resource; });

    // explorer.openEditors.visible（基准默认 9）：列表可视条目上限（超出滚动）。
    const int maxVisible = qMax(1, settingInt(QStringLiteral("explorer.openEditors.visible"), 9));
    // explorer.openEditors.minVisible（基准默认 0）：预分配槽位的最小高度，
    // 编辑器少于 N 时面板仍占 N 行；0 = 动态收缩（默认不变）。超配时钳到
    // maxVisible（预分配是下限语义，不应越过可视上限）。
    const int minVisible = qMin(qMax(0, settingInt(QStringLiteral("explorer.openEditors.minVisible"), 0)), maxVisible);
    // 列表高度 = clamp(条目数, minVisible, maxVisible) × 行高（对位基准
    // OpenEditorsView 布局：条目少时列表收缩、剩余空间归树，超出 maxVisible 滚动）。
    // min == max 钉死布局高度，避免 QListWidget 默认 Expanding 策略把富余空间
    // 拉给列表直至旧 198px 上限——修「条目少时列表与树之间空白过大」。
    const int rows = qBound(minVisible, static_cast<int>(m_openEditorRows.count()), maxVisible);
    m_openEditorsList->setMinimumHeight(rows * 22);
    m_openEditorsList->setMaximumHeight(rows * 22);

    m_openEditorsList->clear();
    for (const OpenEditorRow &row : m_openEditorRows)
    {
        // dirty 徽章（对位基准 dirty badge：● 前缀；active 编辑器由选中态承载）。
        auto *item = new QListWidgetItem(row.dirty ? QStringLiteral("● ") + row.title : row.title, m_openEditorsList);
        item->setData(Qt::UserRole, row.resource);
        if (row.active)
        {
            item->setSelected(true);
            m_openEditorsList->setCurrentItem(item);
        }
    }
}

void ExplorerViewPaneContainer::activateOpenEditor(int row)
{
    if (row < 0 || row >= m_openEditorRows.size() || !m_workbench.editorService())
        return;
    const OpenEditorRow &r = m_openEditorRows.at(row);
    if (r.viewType.isEmpty())
        return;
    const QFileInfo info(r.resource);
    const IResourceEditorInput ref{info.absoluteFilePath(), r.mime, info.fileName()};
    // openEditor 幂等置前（EditorService 对已开资源直接 activateGroupOf）。
    (void)m_workbench.editorService()->openEditor(r.viewType, ref);
}

void ExplorerViewPaneContainer::closeOpenEditor(int row)
{
    if (row < 0 || row >= m_openEditorRows.size() || !m_workbench.editorService())
        return;
    const OpenEditorRow &r = m_openEditorRows.at(row);
    if (r.viewType.isEmpty())
        return;
    const QFileInfo info(r.resource);
    const IResourceEditorInput ref{info.absoluteFilePath(), r.mime, info.fileName()};
    // 关闭走既有 close 命令（禁碰页签本体）：先激活（openEditor 幂等置前，页签
    // 所在组随之激活），再执行 closeActiveEditor 关当前页签。
    const QWidget *opened = m_workbench.editorService()->openEditor(r.viewType, ref);
    if (!opened)
        return;
    QString error;
    (void)commands::commandsRegistry().executeById(QStringLiteral("workbench.action.closeActiveEditor"), QVariantMap(),
                                                   &error);
}

void ExplorerViewPaneContainer::onOpenEditorsContextMenu(const QPoint &pos)
{
    // 右键先选中/激活命中条目（对位基准：菜单作用于该编辑器），再弹 openEditorsContext。
    QListWidgetItem *item = m_openEditorsList->itemAt(pos);
    if (item)
        m_openEditorsList->setCurrentItem(item);
    const int row = m_openEditorsList->currentRow();
    if (row >= 0)
        activateOpenEditor(row);

    auto *services = m_workbench.services();
    auto *ctxMenuSvc = services ? services->accessor().get(Extensions::ContextMenuService) : nullptr;
    struct OpenEditorsDelegate final : IContextMenuMenuDelegate
    {
        QPoint screenPos;
        QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
        QString menuId() const override { return MenuId::openEditorsContext(); }
    } delegate;
    delegate.screenPos = m_openEditorsList->mapToGlobal(pos);
    if (ctxMenuSvc)
        ctxMenuSvc->showContextMenu(delegate);
}

// ---- 拖拽 ----

// drop 落点：paths=拖拽源，targetPath=命中行路径（空=树根），copy=Ctrl 拖，external=外部。
bool ExplorerViewPaneContainer::handleDropAt(const QStringList &paths, const QString &targetPath, bool copy,
                                             bool fromExternal)
{
    if (paths.isEmpty())
        return false;
    // 目标判定（对位基准 findValidPasteFileTarget 的 drop 分支 + 自包含防护）：
    // 纯函数抽离，单测覆盖（test_explorer_dragdrop）。
    const QString targetDir = findValidDropTarget(m_rootPath, targetPath, paths);
    if (targetDir.isEmpty())
        return false;
    return handleDrop(paths, targetDir, copy, fromExternal);
}

bool ExplorerViewPaneContainer::handleDrop(const QStringList &paths, const QString &targetDir, bool copy,
                                           bool fromExternal)
{
    if (paths.isEmpty() || targetDir.isEmpty())
        return false;
    // 拖放确认（基准 explorer.confirmDragAndDrop 默认 true 的行为内置；配置化在排除项）。
    // 树内移动/复制与外部导入统一确认一次，多源聚合文案。
    {
        auto *services = m_workbench.services();
        auto *dialogs = services ? services->accessor().get(Extensions::DialogService) : nullptr;
        if (dialogs)
        {
            const QString verb =
                fromExternal ? QStringLiteral("导入") : (copy ? QStringLiteral("复制") : QStringLiteral("移动"));
            const QString what =
                paths.size() == 1 ? QFileInfo(paths.first()).fileName() : QStringLiteral("%1 个项目").arg(paths.size());
            const auto c =
                dialogs->confirm(QStringLiteral("是否将 %1 %2到 %3？").arg(what, verb, QFileInfo(targetDir).fileName()),
                                 fromExternal ? QStringLiteral("导入") : verb);
            if (!c.confirmed)
                return false;
        }
    }

    bool allOk = true;
    for (const QString &src : paths)
    {
        const QFileInfo info(src);
        if (fromExternal || copy)
        {
            // 外部拖入 = 导入（复制语义）；Ctrl 拖 = 复制。目标名冲突走增量命名（paste 同口径）。
            QString name = info.fileName();
            QString dest = QDir(targetDir).filePath(name);
            while (QFile::exists(dest))
            {
                name = incrementFileName(name, info.isDir());
                dest = QDir(targetDir).filePath(name);
            }
            allOk = allOk &&
                    (info.isDir() ? ::nextpilot::plotscope::files::copyRecursive(src, dest) : QFile::copy(src, dest));
        }
        else
        {
            // 树内拖 = 移动（同盘 rename 原子移动；失败回退复制+删除，与 paste 同口径）。
            QString name = info.fileName();
            QString dest = QDir(targetDir).filePath(name);
            while (QFile::exists(dest))
            {
                name = incrementFileName(name, info.isDir());
                dest = QDir(targetDir).filePath(name);
            }
            bool ok = QFile::rename(src, dest);
            if (!ok)
            {
                ok = info.isDir() ? ::nextpilot::plotscope::files::copyRecursive(src, dest) : QFile::copy(src, dest);
                if (ok)
                    ok = info.isDir() ? QDir(src).removeRecursively() : QFile::remove(src);
            }
            allOk = allOk && ok;
        }
    }
    return allOk;
}

// ---- inline 编辑 ----

void ExplorerViewPaneContainer::startInlineEdit(InlineMode mode, const QModelIndex &proxyIndex,
                                                const QString &initialName)
{
    if (!m_tree || !proxyIndex.isValid())
        return;
    // 对位基准 InlineEditInputBox：行内输入框（左侧文件图标 + 行编辑器）直接以
    // indexWidget 形态覆盖目标行。不走 QAbstractItemView::edit 委托链（NoEditTriggers
    // 下的多重门禁），提交/取消/滚动取消由容器接线，语义与基准一致：
    // Enter 提交、Escape 取消、输入即换图标、默认选中 basename。
    m_inlineMode = mode;
    m_inlineIndex = proxyIndex;
    // rename 提交后行会重排（排序/FileNameRole dataChanged）——移除编辑器必须用
    // persistent index（瞬时 QModelIndex 失效会让 setIndexWidget(nulptr) 空跑，
    // 编辑器残留覆盖在别的行上）。
    QPersistentModelIndex editTarget(proxyIndex);

    auto *box = new QWidget(m_tree->viewport());
    auto *lay = new QHBoxLayout(box);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(2);
    auto *icon = new QLabel(box);
    icon->setObjectName(QStringLiteral("explorerInlineEdit.icon"));
    icon->setFixedSize(16, 16);
    auto *edit = new QLineEdit(box);
    edit->setObjectName(QStringLiteral("explorerInlineEdit.input"));
    edit->setFrame(false);
    lay->addWidget(icon);
    lay->addWidget(edit);
    edit->setText(initialName);
    // 初始图标 = 行当前装饰（目录行保持 folder 形态；文件行为 Seti 文件图标）。
    const QVariant deco = proxyIndex.data(Qt::DecorationRole);
    if (deco.canConvert<QIcon>())
        icon->setPixmap(deco.value<QIcon>().pixmap(16, 16));
    // 输入即换图标（对位基准 InlineEditInputBox 的即时图标反馈）。
    QObject::connect(edit, &QLineEdit::textChanged, box, [icon, edit]() {
        icon->setPixmap(
            WorkbenchThemeService::fileIconFor(edit->text().isEmpty() ? QStringLiteral("file") : edit->text())
                .pixmap(16, 16));
    });
    // Enter 提交（对位基准 commit）。
    QObject::connect(edit, &QLineEdit::returnPressed, box, [this, box, edit, editTarget]() {
        const QString text = edit->text();
        if (editTarget.isValid())
            m_tree->setIndexWidget(editTarget, nullptr);
        else
            box->deleteLater();
        finishInlineEdit(text);
    });
    edit->installEventFilter(this); // Escape 事件经容器 eventFilter 捕获（revert 取消）

    m_tree->setIndexWidget(proxyIndex, box);
    edit->setFocus();
    // 默认选中 basename（对位基准 selectBaseName）：无扩展名整段选中，
    // 有扩展名选到点前（dotfile ".env" 的 dot==0 视为无扩展名，整段选中）。
    const int dot = initialName.lastIndexOf(QLatin1Char('.'));
    if (dot > 0)
        edit->setSelection(0, dot);
    else
        edit->selectAll();
}

bool ExplorerViewPaneContainer::eventFilter(QObject *watched, QEvent *event)
{
    // Escape 取消 inline 编辑（编辑器事件过滤：对位基准 InlineEditInputBox 的 Esc=revert）。
    if (event->type() == QEvent::KeyPress && m_inlineMode != InlineMode::None)
    {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Escape)
        {
            // 取消 = revert：移除编辑器不提交（persistent index 找编辑器宿主行）。
            m_inlineMode = InlineMode::None;
            const QPersistentModelIndex target(m_inlineIndex);
            if (target.isValid())
                m_tree->setIndexWidget(target, nullptr);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ExplorerViewPaneContainer::startInlineRename(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists() || path == m_rootPath)
        return;
    const QModelIndex src = m_model->index(info.absoluteFilePath());
    if (!src.isValid())
        return;
    const QModelIndex proxy = m_iconProxy->mapFromSource(src);
    if (!proxy.isValid())
        return;
    startInlineEdit(InlineMode::Rename, proxy, info.fileName());
}

void ExplorerViewPaneContainer::startInlineCreateFile(const QString &parentDir)
{
    const QModelIndex src = m_model->index(parentDir);
    if (!src.isValid())
        return;
    const QModelIndex proxy = m_iconProxy->mapFromSource(src);
    if (!proxy.isValid())
        return;
    m_inlineParent = parentDir;
    // 对位基准：create 的行内输入出现在该目录行（VisualStudio Code 在其下插入占位行，
    // QFileSystemModel 不支持模型侧临时行——在目录行上就地编辑，语义等价）。
    startInlineEdit(InlineMode::CreateFile, proxy, QStringLiteral("新文件.txt"));
}

void ExplorerViewPaneContainer::startInlineCreateFolder(const QString &parentDir)
{
    const QModelIndex src = m_model->index(parentDir);
    if (!src.isValid())
        return;
    const QModelIndex proxy = m_iconProxy->mapFromSource(src);
    if (!proxy.isValid())
        return;
    m_inlineParent = parentDir;
    startInlineEdit(InlineMode::CreateFolder, proxy, QStringLiteral("新建文件夹"));
}

void ExplorerViewPaneContainer::finishInlineEdit(const QString &text)
{
    const InlineMode mode = m_inlineMode;
    const QString name = text.trimmed();
    m_inlineMode = InlineMode::None;
    if (name.isEmpty())
        return;
    if (mode == InlineMode::Rename)
    {
        const QModelIndex src = m_iconProxy ? m_iconProxy->mapToSource(m_inlineIndex) : QModelIndex();
        if (!src.isValid())
            return;
        const QFileInfo info(m_model->filePath(src));
        // 与既有 renameFile handler 同口径（QFile::rename 落盘）；模型经 FileNameRole
        // dataChanged 自动重排（视图层显隐由既有钩子重应用）。
        const QString dest = QDir(info.absolutePath()).filePath(name);
        if (dest != info.absoluteFilePath() && !QFile::exists(dest))
            (void)QFile::rename(info.absoluteFilePath(), dest);
        return;
    }
    // create：父目录 + 名字 → 创建（与既有 newFile/newFolder handler 同口径）。
    if (m_inlineParent.isEmpty())
        return;
    const QString target = QDir(m_inlineParent).filePath(name);
    if (QFile::exists(target))
        return;
    if (mode == InlineMode::CreateFile)
    {
        QFile f(target);
        if (f.open(QIODevice::WriteOnly))
            f.close();
    }
    else if (mode == InlineMode::CreateFolder)
    {
        (void)QDir(m_inlineParent).mkdir(name);
    }
}

void ExplorerViewPaneContainer::cancelInlineEdit()
{
    if (m_inlineMode == InlineMode::None || !m_tree)
        return;
    m_inlineMode = InlineMode::None;
    // 移除 indexWidget，不提交（对位基准滚动取消 revert 口径；persistent index
    // 抗行重排——瞬时索引在模型 relayout 后会失效）。
    const QPersistentModelIndex target(m_inlineIndex);
    if (target.isValid())
        m_tree->setIndexWidget(target, nullptr);
}

// ---- autoReveal 消费（编辑器-文件映射降级：打开文件成功后 reveal/选中）----

void ExplorerViewPaneContainer::revealInTree(const QString &path)
{
    if (!m_tree || !m_iconProxy)
        return;
    // explorer.autoReveal（基准默认 true；枚举 true/false/"focusNoScroll"）：
    //   false → 不 reveal；focusNoScroll → 选中但不滚动；true → 选中并滚动到可见。
    QString mode = QStringLiteral("true");
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonValue raw = config->getValue(QStringLiteral("explorer.autoReveal"));
            if (raw.isBool())
                mode = raw.toBool() ? QStringLiteral("true") : QStringLiteral("false");
            else if (raw.isString())
                mode = raw.toString();
        }
    if (mode == QStringLiteral("false"))
        return;

    const QFileInfo info(path);

    // explorer.autoRevealExclude（基准 explorerView.ts FilesFilter 同款合并语义）：
    // 命中 pattern→true 的文件或其任一祖先目录 → 不 reveal/不选中（基准口径：目录命中
    // 即整棵子树排除）；pattern→false 反排除。
    if (auto *services = m_workbench.services())
        if (auto *config = services->accessor().get(Extensions::ConfigSpecs))
        {
            const QJsonObject exclude = config->getValue(QStringLiteral("explorer.autoRevealExclude")).toObject();
            QStringList extra, negated;
            for (auto it = exclude.begin(); it != exclude.end(); ++it)
                (it.value().toBool() ? extra : negated) << it.key();
            for (QFileInfo p = info; p.exists(); p = QFileInfo(p.absolutePath()))
            {
                if (isExcludedByPatterns(p.fileName(), extra, negated))
                    return;
                if (p.absoluteFilePath() == m_rootPath)
                    break; // 工作区根自身不参与裁决
            }
        }

    // 逐层展开父目录链，选中目标行。
    QModelIndex src = m_model->index(info.absoluteFilePath());
    if (!src.isValid())
        return;
    QModelIndex proxy = m_iconProxy->mapFromSource(src);
    if (!proxy.isValid())
        return;
    // 展开祖先（从根到目标）。
    QModelIndexList chain;
    for (QModelIndex p = proxy.parent(); p.isValid(); p = p.parent())
        chain.prepend(p);
    for (const QModelIndex &p : chain)
        m_tree->expand(p);
    m_tree->setCurrentIndex(proxy);
    m_tree->selectionModel()->select(proxy, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    if (mode == QStringLiteral("true"))
        m_tree->scrollTo(proxy, QAbstractItemView::EnsureVisible);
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

    const bool opened = editors->openEditor(viewType, ref) != nullptr;
    if (!opened)
    {
        // viewType 命中但 provider 拒收
        // （如 binary 被 default 编辑器 canOpen 拒绝）时写 file-explorer 诊断消息，
        // 不静默失败。
        m_workbench.appendMessage(QStringLiteral("warn"), QStringLiteral("file-explorer"),
                                  QStringLiteral("编辑器打开失败（viewType=%1）：%2").arg(viewType, ref.resource),
                                  ref.resource);
        return false;
    }
    revealInTree(info.absoluteFilePath()); // explorer.autoReveal 消费点
    return true;
}

void ExplorerViewPaneContainer::refreshTree()
{
    if (!m_tree || !m_model)
        return;
    // 记录旧展开集（绝对路径；对位基准 explorerService.refresh 的展开保持语义）。
    QSet<QString> expanded;
    // 遍历起点是视图的根行（buildTree 里 setRootIndex 到工作区根），不是源模型的顶层：
    // 从 QModelIndex() 起会遍历文件系统根的项，工作区里的目录一个也碰不到。
    const std::function<void(const QModelIndex &)> collect = [&](const QModelIndex &proxyParent) {
        for (int r = 0; r < m_iconProxy->rowCount(proxyParent); ++r)
        {
            const QModelIndex proxyIdx = m_iconProxy->index(r, 0, proxyParent);
            if (m_tree->isExpanded(proxyIdx))
                expanded.insert(m_model->filePath(m_iconProxy->mapToSource(proxyIdx)));
            collect(proxyIdx);
        }
    };
    collect(m_tree->rootIndex());

    // 整树重建（全新"模型 + 代理 + 树"对象图）：外部新增/删除的条目重新可见；
    // 模型/代理层同步换新，不残留旧对象的过滤态。
    buildTree();

    // 展开集恢复：QFileSystemModel 逐目录异步加载（macOS 上比 Linux 慢一档）。
    // 同步阶段对本命令内可见的展开集做稳定等待（对齐原实现）：调用方（含验收测试）
    // 在 refresh 返回后立即读展开态，纯异步回调来不及；每轮重查已展开项，扛 relayout。
    // 同步窗口仍未恢复的（慢加载目录）留给下面的 directoryLoaded + 定时器异步兜底。
    QSet<QString> stillPending = expanded;
    QElapsedTimer settle;
    settle.start();
    while (!stillPending.isEmpty() && settle.elapsed() < 2000)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        bool stable = true;
        for (const QString &path : stillPending)
        {
            QModelIndex src = m_model->index(path);
            if (!src.isValid())
            {
                const QFileInfo fi(path);
                const QModelIndex parent = m_model->index(fi.absolutePath());
                if (parent.isValid() && m_model->canFetchMore(parent))
                    m_model->fetchMore(parent);
                src = m_model->index(path);
            }
            if (!src.isValid())
            {
                stable = false;
                continue;
            }
            const QModelIndex proxyIdx = m_iconProxy->mapFromSource(src);
            if (!proxyIdx.isValid())
            {
                stable = false;
                continue;
            }
            if (!m_tree->isExpanded(proxyIdx))
                m_tree->expand(proxyIdx);
            if (!m_tree->isExpanded(proxyIdx))
                stable = false;
        }
        if (stable)
        {
            stillPending.clear();
            break;
        }
    }
    m_pendingExpand = stillPending;
    if (m_pendingExpand.isEmpty())
        return;
    QObject::connect(m_model, &QFileSystemModel::directoryLoaded, this, [this](const QString &) {
        restorePendingExpand();
        if (m_pendingExpand.isEmpty())
            QObject::disconnect(m_model, &QFileSystemModel::directoryLoaded, this, nullptr);
    });
    // 异步重试兜底：目录已加载但代理行映射/视图首帧还没就绪时，directoryLoaded 不会再发，
    // 靠 16ms 一轮的重试把剩下的补上（上限 ~3.2s，超过即放弃并清集，不阻塞事件循环）。
    m_expandRestoreTries = 0;
    if (!m_expandRestoreTimer.isActive())
    {
        m_expandRestoreTimer.setInterval(16);
        QObject::disconnect(&m_expandRestoreTimer, nullptr, this, nullptr);
        QObject::connect(&m_expandRestoreTimer, &QTimer::timeout, this, [this] {
            if (m_expandRestoreTries++ >= 200 || m_pendingExpand.isEmpty())
            {
                m_expandRestoreTimer.stop();
                if (m_pendingExpand.isEmpty())
                    m_pendingExpand.clear();
                return;
            }
            restorePendingExpand();
            if (m_pendingExpand.isEmpty())
                m_expandRestoreTimer.stop();
        });
        m_expandRestoreTimer.start();
    }
}

void ExplorerViewPaneContainer::restorePendingExpand()
{
    if (!m_tree || !m_model || !m_iconProxy || m_pendingExpand.isEmpty())
        return;
    // 从浅到深：祖先先展开，深层目录的行才会被视图真正展开。
    QStringList paths = m_pendingExpand.values();
    std::sort(paths.begin(), paths.end(),
              [](const QString &a, const QString &b) { return a.count(QLatin1Char('/')) < b.count(QLatin1Char('/')); });
    for (const QString &path : paths)
    {
        QModelIndex restored = m_model->index(path);
        if (!restored.isValid())
        {
            // QFileSystemModel 对未加载的目录 index() 返回无效，且不会主动加载：
            // 逐级 fetchMore 父目录把目标目录拉进模型（否则同步窗口内永远恢复不到）。
            const QFileInfo fi(path);
            const QModelIndex parent = m_model->index(fi.absolutePath());
            if (parent.isValid() && m_model->canFetchMore(parent))
                m_model->fetchMore(parent);
            restored = m_model->index(path);
        }
        if (!restored.isValid())
            continue; // 仍未加载，等下一次 directoryLoaded / 重试
        const QModelIndex pIdx = m_iconProxy->mapFromSource(restored);
        if (!pIdx.isValid())
            continue;
        if (!m_tree->isExpanded(pIdx))
            m_tree->expand(pIdx);
        if (m_tree->isExpanded(pIdx))
            m_pendingExpand.remove(path);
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
    setSelectionContextKeys(); // 右键作用对象 = 命中行 + 选中集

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

} // namespace nextpilot::plotscope::workbench::files
