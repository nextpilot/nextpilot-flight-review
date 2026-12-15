// [E2/E2-R1] refresh/collapse 命令集成验收（workbench.files.action.refreshFilesExplorer /
// collapseExplorerFolders；对位 explorerView.ts:1156/1186 命令入口）。
// 验收口径：外部新增文件后 refresh 可见、目录展开集保持、collapse 全树折叠；
// 同时核对 files.exclude 默认表在真实树的视图层隐藏语义（.git 在模型中存在但
// setRowHidden 不可见——E2-R1 裁决：过滤在视图层，模型层不过滤）。

#include "platform/commands/common/commands.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/files/browser/explorerViewlet.h"

#include <QAbstractProxyModel>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QPixmap>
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

TEST_CASE("explorerRefresh: refresh 重扫可见 + 展开集保持；collapse 全折叠；.git 视图层隐藏")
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

    const QModelIndex root = tree->rootIndex();

    // 等待 QFileSystemModel 填充（异步：Windows CI 上转一次事件循环不够）。
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && viewModel->rowCount(root) < 3)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (viewModel->canFetchMore(root))
            viewModel->fetchMore(root);
    }
    REQUIRE(viewModel->rowCount(root) >= 3);

    const auto findRow = [&](const QModelIndex &parent, const QString &name) {
        for (int r = 0; r < viewModel->rowCount(parent); ++r)
        {
            const QModelIndex c = viewModel->index(r, 0, parent);
            if (viewModel->data(c, Qt::DisplayRole).toString() == name)
                return c;
        }
        return QModelIndex();
    };

    // .git：模型里存在（identity 代理不过滤），视图层 setRowHidden 隐藏。
    // setRowHidden 按位置寻址而 QFileSystemModel 动态重排会清 hidden 标记，
    // 重应用挂 paintEvent（用户所见口径恒真）：断言前做一次同步绘制。
    QPixmap paintProbe(1, 1);
    tree->render(&paintProbe);
    const QModelIndex gitIdx = findRow(root, QStringLiteral(".git"));
    REQUIRE(gitIdx.isValid());
    CHECK(tree->isRowHidden(gitIdx.row(), root));
    const QModelIndex aIdx = findRow(root, QStringLiteral("A"));
    REQUIRE(aIdx.isValid());
    CHECK(!tree->isRowHidden(aIdx.row(), root));
    const QModelIndex fIdx = findRow(root, QStringLiteral("F.txt"));
    REQUIRE(fIdx.isValid());
    CHECK(!tree->isRowHidden(fIdx.row(), root));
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

    // refresh 重建整树（全新"模型 + 代理 + 树"对象图）：重新取树与模型句柄，
    // 旧句柄指向已被 refresh 回收的对象，继续使用是悬空访问。
    tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    viewModel = tree->model();
    REQUIRE(viewModel != nullptr);
    const QModelIndex rootAfter = tree->rootIndex();
    REQUIRE(rootAfter.isValid());

    // 外部新增可见（模型异步填充：等待 4 行齐——A/.git/F.txt/new.txt）。
    QElapsedTimer waiter2;
    waiter2.start();
    while (waiter2.elapsed() < 2000 && viewModel->rowCount(rootAfter) < 4)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (viewModel->canFetchMore(rootAfter))
            viewModel->fetchMore(rootAfter);
    }
    REQUIRE(viewModel->rowCount(rootAfter) >= 4);
    const QModelIndex aAfter = findRow(rootAfter, QStringLiteral("A"));
    REQUIRE(aAfter.isValid());
    // QFileSystemModel 填充是异步的（目录经线程加载、行经事件循环到达）：
    // 单次 fetchMore 后立即断言在 CI 上会竞态，等待循环直到命中或超时。
    QModelIndex bIdx;
    QModelIndex newIdx;
    QElapsedTimer waiter3;
    waiter3.start();
    while (waiter3.elapsed() < 2000 && (!bIdx.isValid() || !newIdx.isValid()))
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (viewModel->canFetchMore(aAfter))
            viewModel->fetchMore(aAfter);
        bIdx = findRow(aAfter, QStringLiteral("b.txt"));
        newIdx = findRow(rootAfter, QStringLiteral("new.txt"));
    }
    CHECK(bIdx.isValid());
    CHECK(newIdx.isValid());

    // 展开集按旧状态恢复：A 仍展开；排除表在视图层仍生效（.git 行隐藏）。
    CHECK(tree->isExpanded(aAfter));
    tree->render(&paintProbe); // 同步绘制 → paintEvent 重应用排除表
    const QModelIndex gitAfter = findRow(rootAfter, QStringLiteral(".git"));
    REQUIRE(gitAfter.isValid());
    CHECK(tree->isRowHidden(gitAfter.row(), rootAfter));

    // collapse：全树折叠（基准 ExplorerView.collapseAll）。
    (void)ci::commandsRegistry().executeById(QStringLiteral("workbench.files.action.collapseExplorerFolders"),
                                             QVariantMap(), &error);
    CHECK(error.isEmpty());
    CHECK(!tree->isExpanded(findRow(rootAfter, QStringLiteral("A"))));
}
