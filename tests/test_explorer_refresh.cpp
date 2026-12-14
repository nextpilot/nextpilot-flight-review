// [E2] refresh/collapse 命令集成验收（workbench.files.action.refreshFilesExplorer /
// collapseExplorerFolders；对位 explorerView.ts:1156/1186 命令入口）。
// 验收口径：外部新增文件后 refresh 可见、目录展开集保持、collapse 全树折叠；
// 同时核对 files.exclude 默认表在真实树里的整棵隐藏语义（.git 目录不可见）。

#include "platform/commands/common/commands.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/files/browser/explorerViewlet.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QTreeView>

#include "doctest_compat.h"

namespace ci = nextpilot::plotscope::commands;

namespace {

QApplication &app()
{
    static char arg0[] = "test_explorer_refresh";
    static char *argv[] = {arg0};
    static int argc = 1;
    // 堆分配且不析构：析构推迟到 exit() 会撞悬空子对象（对位 test_file_actions_semantics 的处理）。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    CHECK(file.open(QIODevice::WriteOnly));
    file.write(content);
    file.close();
}

} // namespace

TEST_CASE("explorerRefresh: refresh 重扫可见 + 展开集保持；collapse 全折叠；.git 整棵隐藏")
{
    (void)app();
    // ws/{A/{a.txt}, .git/{HEAD}, F.txt}
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString ws = dir.path();
    REQUIRE(QDir().mkpath(ws + QStringLiteral("/A")));
    REQUIRE(QDir().mkpath(ws + QStringLiteral("/.git")));
    writeFile(ws + QStringLiteral("/A/a.txt"), "a\n");
    writeFile(ws + QStringLiteral("/.git/HEAD"), "ref\n");
    writeFile(ws + QStringLiteral("/F.txt"), "f\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-refresh-test");
    spec.displayName = QStringLiteral("Explorer Refresh Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, dir.filePath(QStringLiteral("settings.json")), QString());
    wb.startup();

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    QAbstractItemModel *viewModel = tree->model();
    REQUIRE(viewModel != nullptr);

    const auto findRow = [&](const QModelIndex &parent, const QString &name) {
        for (int r = 0; r < viewModel->rowCount(parent); ++r)
        {
            const QModelIndex c = viewModel->index(r, 0, parent);
            if (viewModel->data(c, Qt::DisplayRole).toString() == name)
                return c;
        }
        return QModelIndex();
    };
    const QModelIndex root = tree->rootIndex();

    // 等待 QFileSystemModel 填充。
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && viewModel->rowCount(root) < 2)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (viewModel->canFetchMore(root))
            viewModel->fetchMore(root);
    }

    // .git 目录整棵隐藏（files.exclude 默认表在真实树的落地）。
    CHECK(findRow(root, QStringLiteral(".git")).isValid() == false);
    const QModelIndex aIdx = findRow(root, QStringLiteral("A"));
    REQUIRE(aIdx.isValid());
    CHECK(findRow(root, QStringLiteral("F.txt")).isValid());
    tree->expand(aIdx);

    // 展开集保持是 refresh 的基准语义（explorerService.refresh 不收树）。
    CHECK(tree->isExpanded(aIdx));

    // 外部新增文件后 refresh 强制重扫：必须可见。
    writeFile(ws + QStringLiteral("/A/b.txt"), "b\n");
    writeFile(ws + QStringLiteral("/new.txt"), "n\n");
    QString error;
    (void)ci::commandsRegistry().executeById(QStringLiteral("workbench.files.action.refreshFilesExplorer"),
                                             QVariantMap(), &error);
    CHECK(error.isEmpty());

    // 自研模型增量重扫（同名节点复用、指针稳定）：树/模型句柄不重建，rootIndex
    // 仍是 invalid 虚拟根（根层 = rootPath 条目，无独立根行）。
    CHECK(tree->rootIndex().isValid() == false);

    // 外部新增可见（重扫同步完成，无需事件循环等待）。
    const QModelIndex aAgain = findRow(root, QStringLiteral("A"));
    REQUIRE(aAgain.isValid());
    while (viewModel->canFetchMore(aAgain))
        viewModel->fetchMore(aAgain);
    CHECK(findRow(aAgain, QStringLiteral("b.txt")).isValid());
    CHECK(findRow(root, QStringLiteral("new.txt")).isValid());

    // 展开集按旧状态恢复：A 仍展开；排除表仍生效（.git 不可见）。
    CHECK(tree->isExpanded(aAgain));
    CHECK(findRow(root, QStringLiteral(".git")).isValid() == false);

    // collapse：全树折叠（基准 ExplorerView.collapseAll）。
    (void)ci::commandsRegistry().executeById(QStringLiteral("workbench.files.action.collapseExplorerFolders"),
                                             QVariantMap(), &error);
    CHECK(error.isEmpty());
    CHECK(!tree->isExpanded(findRow(root, QStringLiteral("A"))));
}
