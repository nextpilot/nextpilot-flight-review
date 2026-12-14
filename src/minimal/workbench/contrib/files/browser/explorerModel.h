#pragma once

// ExplorerModel —— 文件树模型（对位 VSCode FileDataSource + FileFilter 组合：
// explorerViewer.ts 的 FilesFilter 尊重 files.exclude，FileDataSource 懒加载目录）。
//
// 为什么不用 QFileSystemModel + QSortFilterProxyModel：
//   Qt 6.8.3 实测（探针复现）QSFPM 开启过滤后，QFileSystemModel 的异步 rootPathChanged
//   reset / watcher 动态插入会重建 QSFPM 内部映射，视图持有的持久 proxy index 访问越界
//   （段错误，无过滤时同样窗口必崩）。自研模型把"过滤 + 懒加载 + 重扫"收进一层，
//   QModelIndex 直接编码节点指针，天然稳定。
//
// 语义：
//   - filter = QDir::AllEntries | NoDotAndDotDot | Hidden（dotfile 默认显示）
//     + files.exclude 默认表黑名单（files.contribution.h，目录命中整棵隐藏）；
//   - 懒加载：目录行 canFetchMore → fetchMore 同步 readdir（本地目录），按
//     "目录优先 + 名字字典序"插入（对位基准 explorer 排序）；
//   - watcher：QFileSystemWatcher 非递归监视已加载目录，外部增删自动增删行；
//   - refresh()：强制重扫全部已加载节点（对位基准 explorerService.refresh →
//     tree.updateChildren 的展开保持语义——视图层记录展开集后恢复）；
//   - DecorationRole：文件 = Seti 彩色图标（fileIconFor，纯路径口径）；目录 =
//     codicon folder/folder-opened 两态单色（1.148.0 默认文件图标主题 Seti 的
//     hasFolderIcons=false，无 folder 定义，codicon 单色才是基准事实口径），
//     展开态由 setView 注入的树读取，展开/收起信号触发单行重绘。

#include <QAbstractItemModel>
#include <QAbstractItemView> // QPointer 成员需完整类型
#include <QFileInfo>
#include <QPointer>
#include <QSet>

class QFileSystemWatcher;

namespace nextpilot::plotscope::workbench::files {

class ExplorerModel final : public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit ExplorerModel(QObject *parent = nullptr);
    ~ExplorerModel() override;

    void setRootPath(const QString &path);
    QString rootPath() const { return m_rootPath; }

    // 视图注入（目录图标两态读展开态；展开/收起由视图侧触发 refreshIndex）。
    void setView(QAbstractItemView *view) { m_view = view; }

    // 按绝对路径定位节点（refresh 恢复展开集用；未加载/不存在返回 invalid）。
    QModelIndex indexForPath(const QString &path) const;
    QString filePath(const QModelIndex &index) const;
    QFileInfo fileInfo(const QModelIndex &index) const;

    // 强制重扫全部已加载节点（外部新增/删除重新可见；对位基准 refresh）。
    void refreshAll();

    // 单行重绘（展开/收起后 folder ↔ folder-opened 两态刷新；视图侧触发）。
    void refreshIndex(const QModelIndex &index);

    // 主题切换：全部已加载行重绘（文件 Seti 资源 / 目录 codicon 都重取）。
    void refreshIcons();

    // QAbstractItemModel
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool hasChildren(const QModelIndex &parent = QModelIndex()) const override;
    bool canFetchMore(const QModelIndex &parent = QModelIndex()) const override;
    void fetchMore(const QModelIndex &parent) override;

signals:
    // 目录内容被 watcher 重扫（诊断/测试观察点）。
    void directoryRescanned(const QString &path);

private:
    struct Node
    {
        QString path;
        QString name;
        bool isDir = false;
        bool loaded = false; // 目录内容已读出
        std::vector<Node *> children;
        Node *parent = nullptr;
    };

    Node *nodeFor(const QModelIndex &index) const;
    QModelIndex indexForNode(Node *node) const;
    // readdir + 黑名单过滤 + 排序 + 规范 insert/remove（外部 watcher 增删与
    // fetchMore 首次加载共用）。
    void populate(Node *node);
    void clearChildren(Node *node);
    Node *createNode(const QFileInfo &info, Node *parent);
    void destroyNode(Node *node);
    void watchLoadedDirectories();

    QString m_rootPath;
    Node *m_rootNode = nullptr; // 虚拟根：children 即 rootPath 下条目
    QFileSystemWatcher *m_watcher = nullptr;
    QPointer<QAbstractItemView> m_view; // 目录图标两态读展开态
};

} // namespace nextpilot::plotscope::workbench::files
