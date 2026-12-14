#include "explorerModel.h"

#include "files.contribution.h" // files.exclude 默认排除表

#include "workbench/services/themes/browser/workbenchThemeService.h"

#include <QAbstractItemView>
#include <QCollator>
#include <QDir>
#include <QFileSystemWatcher>
#include <QHash>
#include <QSet>
#include <QTreeView>

#include <algorithm>
#include <functional>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 排序口径：目录优先，再按名字本地化字典序（对位基准 explorer 排序）。
QCollator makeCollator()
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    return collator;
}
} // namespace

ExplorerModel::ExplorerModel(QObject *parent) : QAbstractItemModel(parent)
{
    m_rootNode = new Node;
    m_rootNode->isDir = true; // 虚拟根承载 rootPath 层（canFetchMore/fetchMore 与普通目录同口径）
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &path) {
        // 外部增删自动同步（对位基准 fileService watcher）：对该节点重扫。
        const QModelIndex idx = indexForPath(path);
        if (idx.isValid())
            populate(nodeFor(idx));
        else if (path == m_rootPath)
            populate(m_rootNode); // 根行不作为可寻址 index，根层变化走虚拟根重扫
        Q_EMIT directoryRescanned(path);
    });
}

ExplorerModel::~ExplorerModel()
{
    clearChildren(m_rootNode);
    delete m_rootNode;
}

void ExplorerModel::setRootPath(const QString &path)
{
    const QFileInfo info(path);
    m_rootPath = info.isDir() ? info.absoluteFilePath() : QString();
    m_rootNode->path = m_rootPath; // 虚拟根承载 rootPath（populate/watcher 读该层目录用）
    clearChildren(m_rootNode);
    m_rootNode->loaded = false; // rootPath 层由 fetchMore 触发加载
    watchLoadedDirectories();
}

ExplorerModel::Node *ExplorerModel::nodeFor(const QModelIndex &index) const
{
    if (!index.isValid())
        return m_rootNode;
    return static_cast<Node *>(index.internalPointer());
}

QModelIndex ExplorerModel::indexForNode(Node *node) const
{
    if (node == nullptr || node->parent == nullptr)
        return QModelIndex();
    const int row = static_cast<int>(std::find(node->parent->children.begin(), node->parent->children.end(), node) -
                                     node->parent->children.begin());
    return createIndex(row, 0, node);
}

QModelIndex ExplorerModel::indexForPath(const QString &path) const
{
    const QFileInfo info(path);
    if (m_rootPath.isEmpty() || !info.isDir() && !info.isFile())
        return QModelIndex();
    const QString abs = info.absoluteFilePath();
    if (abs == m_rootPath || info.isRoot())
        return QModelIndex(); // 根行不作为可寻址 index（对位 QFileSystemModel rootPath 行为）

    // 沿路径逐层下潜：只经过已加载的目录。
    QStringList parts = abs.mid(m_rootPath.length() + 1).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    Node *current = m_rootNode;
    for (const QString &part : parts)
    {
        Node *next = nullptr;
        for (Node *child : current->children)
            if (child->name == part)
            {
                next = child;
                break;
            }
        if (next == nullptr)
            return QModelIndex();
        current = next;
    }
    return indexForNode(current);
}

QString ExplorerModel::filePath(const QModelIndex &index) const
{
    const Node *node = nodeFor(index);
    return (index.isValid() && node != nullptr) ? node->path : QString();
}

QFileInfo ExplorerModel::fileInfo(const QModelIndex &index) const { return QFileInfo(filePath(index)); }

void ExplorerModel::clearChildren(Node *node)
{
    for (Node *child : node->children)
        destroyNode(child);
    node->children.clear();
    node->loaded = false;
}

void ExplorerModel::destroyNode(Node *node)
{
    for (Node *child : node->children)
        destroyNode(child);
    delete node;
}

void ExplorerModel::watchLoadedDirectories()
{
    // 监视所有已加载目录（QFileSystemWatcher 非递归：深层目录在展开时挂载）。
    const QStringList current = m_watcher->directories();
    if (!current.isEmpty())
        m_watcher->removePaths(current);
    QStringList toWatch;
    std::function<void(Node *)> collect = [&](Node *node) {
        if (node->loaded && node->isDir)
            toWatch << node->path;
        for (Node *child : node->children)
            collect(child);
    };
    collect(m_rootNode);
    if (!toWatch.isEmpty())
        m_watcher->addPaths(toWatch);
}

void ExplorerModel::populate(Node *node)
{
    const QModelIndex parentIndex = indexForNode(node);
    const QFileInfoList entries =
        QDir(node->path).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDir::Name);
    // 黑名单过滤（files.exclude 默认表；目录命中整棵隐藏——children 不读入）。
    QList<QFileInfo> visible;
    for (const QFileInfo &e : entries)
        if (!isExcludedByDefaults(e.fileName()))
            visible << e;

    // 排序口径：目录优先，再按名字本地化字典序（对位基准 explorer 排序）。
    // collator 为 static 局部变量：lambda 内直接引用（显式捕获 static 是 ill-formed，
    // GCC 容忍、clang 报 clang-diagnostic-error——CI tidy 阻断点）。
    static const QCollator collator = makeCollator();
    std::sort(visible.begin(), visible.end(), [](const QFileInfo &a, const QFileInfo &b) {
        const bool aDir = a.isDir();
        const bool bDir = b.isDir();
        if (aDir != bDir)
            return aDir > bDir; // 目录优先
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });

    // 增量合并（对位 QFileSystemModel watcher 增量语义）：同名节点复用、QModelIndex
    // 内部指针稳定——外部增删不搬动幸存行，防止"重扫后旧 index 悬空"（与 QSFPM
    // 陷阱同类根因）。新增创建、消失销毁；顺序变化走 layoutChanged 官方迁移模式。
    QHash<QString, Node *> oldByName;
    for (Node *child : node->children)
        oldByName.insert(child->name, child);
    QList<Node *> desired;
    QSet<Node *> fresh;
    for (const QFileInfo &e : visible)
    {
        Node *child = oldByName.take(e.fileName());
        if (child == nullptr)
        {
            child = new Node;
            child->parent = node;
            fresh.insert(child);
        }
        child->path = e.absoluteFilePath();
        child->name = e.fileName();
        child->isDir = e.isDir();
        desired << child;
    }

    // ① 消失的行：按当前顺序连续区间批量 begin/endRemoveRows 后销毁子树。
    const auto isRemoved = [&oldByName](Node *child) { return oldByName.contains(child->name); };
    for (int i = 0; i < static_cast<int>(node->children.size());)
    {
        if (!isRemoved(node->children[static_cast<size_t>(i)]))
        {
            ++i;
            continue;
        }
        const int start = i;
        while (i < static_cast<int>(node->children.size()) && isRemoved(node->children[static_cast<size_t>(i)]))
            ++i;
        if (parentIndex.isValid())
            beginRemoveRows(parentIndex, start, i - 1);
        for (int r = start; r < i; ++r)
        {
            Node *removed = node->children[static_cast<size_t>(start)];
            node->children.erase(node->children.begin() + start);
            destroyNode(removed);
        }
        if (parentIndex.isValid())
            endRemoveRows();
    }

    // ② 新增的行：按 desired 位次逐个 begin/endInsertRows（复用行不搬动；插入后
    // 若剩余顺序与 desired 不一致，由 ③ 终排）。
    for (int di = 0; di < desired.size(); ++di)
    {
        Node *child = desired[di];
        if (!fresh.contains(child))
            continue;
        const int at = std::min(di, static_cast<int>(node->children.size()));
        if (parentIndex.isValid())
            beginInsertRows(parentIndex, at, at);
        node->children.insert(node->children.begin() + at, child);
        if (parentIndex.isValid())
            endInsertRows();
    }

    // ③ 终排：children 与 desired 同集合；顺序不一致时用 layoutChanged 迁移持久索引
    // （节点指针不变，只挪行号——对位 Qt 官方 persistent index 迁移模式）。
    bool orderChanged = node->children.size() != desired.size();
    for (size_t i = 0; !orderChanged && i < node->children.size(); ++i)
        orderChanged = node->children[i] != desired[i];
    if (orderChanged)
    {
        const QModelIndexList persistent = persistentIndexList();
        layoutAboutToBeChanged();
        node->children.assign(desired.cbegin(), desired.cend());
        for (const QModelIndex &p : persistent)
            changePersistentIndex(p, indexForNode(nodeFor(p)));
        layoutChanged();
    }

    node->loaded = true;
    watchLoadedDirectories();
}

void ExplorerModel::refreshAll()
{
    // 全部已加载节点重扫（watcher 兜底；根层未加载则不动——视图根层始终已加载）。
    std::function<void(Node *)> rescan = [&](Node *node) {
        if (node->loaded && node->isDir)
            populate(node);
        for (Node *child : node->children)
            rescan(child);
    };
    rescan(m_rootNode);
    Q_EMIT dataChanged(QModelIndex(), QModelIndex(), {});
}

void ExplorerModel::refreshIndex(const QModelIndex &index)
{
    if (index.isValid())
        Q_EMIT dataChanged(index, index, {Qt::DecorationRole});
}

void ExplorerModel::refreshIcons()
{
    // 全树递归重绘（主题切换）。
    std::function<void(const QModelIndex &)> repaint = [&](const QModelIndex &parent) {
        const int rows = rowCount(parent);
        if (rows > 0)
            Q_EMIT dataChanged(index(0, 0, parent), index(rows - 1, 0, parent), {Qt::DecorationRole});
        for (int r = 0; r < rows; ++r)
            repaint(index(r, 0, parent));
    };
    repaint(QModelIndex());
}

QModelIndex ExplorerModel::index(int row, int column, const QModelIndex &parent) const
{
    if (row < 0 || column != 0)
        return QModelIndex();
    Node *parentNode = nodeFor(parent);
    if (row >= static_cast<int>(parentNode->children.size()))
        return QModelIndex();
    return createIndex(row, column, parentNode->children[static_cast<size_t>(row)]);
}

QModelIndex ExplorerModel::parent(const QModelIndex &child) const
{
    const Node *node = nodeFor(child);
    if (child.isValid() && node != nullptr && node->parent != nullptr && node->parent != m_rootNode)
        return indexForNode(const_cast<Node *>(node->parent));
    return QModelIndex();
}

int ExplorerModel::rowCount(const QModelIndex &parent) const
{
    return static_cast<int>(nodeFor(parent)->children.size());
}

int ExplorerModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return 1;
}

QVariant ExplorerModel::data(const QModelIndex &index, int role) const
{
    const Node *node = nodeFor(index);
    if (!index.isValid() || node == nullptr)
        return QVariant();
    if (role == Qt::DisplayRole)
        return node->name;
    if (role == Qt::DecorationRole && index.column() == 0)
    {
        if (node->isDir)
        {
            // 两态目录图标（基准：Seti 无 folder 定义，codicon 单色两态随主题着色）。
            const auto *tree = qobject_cast<const QTreeView *>(m_view.data());
            const bool open = tree != nullptr && tree->isExpanded(index);
            const QString name = open ? QStringLiteral("folder-opened") : QStringLiteral("folder");
            return WorkbenchThemeService::iconFor({name});
        }
        return WorkbenchThemeService::fileIconFor(node->path);
    }
    return QVariant();
}

bool ExplorerModel::hasChildren(const QModelIndex &parent) const
{
    const Node *node = nodeFor(parent);
    if (!parent.isValid() || node == nullptr)
        return true;
    if (!node->isDir)
        return false;
    return !node->loaded || !node->children.empty();
}

bool ExplorerModel::canFetchMore(const QModelIndex &parent) const
{
    const Node *node = nodeFor(parent);
    return node != nullptr && node->isDir && !node->loaded;
}

void ExplorerModel::fetchMore(const QModelIndex &parent)
{
    Node *node = nodeFor(parent);
    if (node != nullptr && node->isDir && !node->loaded)
        populate(node);
}

} // namespace nextpilot::plotscope::workbench::files
