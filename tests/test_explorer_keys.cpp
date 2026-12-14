// [E2] 文件树键位表单测（fileActions.contribution 键位表：键 → 命令 id 映射，逐键对位基准）。
// when 谓词（root/writable/folder/trashable/cut）由 ExplorerKeyState 表达，纯函数可单测；
// 集成段：真实文件树 QTest::keyClick 注入 → context key / 真实文件操作断言。

#include "workbench/contrib/files/browser/fileActions.contribution.h"

#include <QKeyEvent>

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::files::explorerCommandForKey;
using nextpilot::plotscope::workbench::files::ExplorerKeyState;

namespace {
QKeyEvent key(Qt::Key key, Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    return QKeyEvent(QEvent::KeyPress, key, mods);
}

// 基准 FilesExplorerFocus 默认态：有聚焦资源、可写、可回收站、非根、非目录。
ExplorerKeyState baseState()
{
    ExplorerKeyState s;
    s.hasFocusPath = true;
    return s;
}
} // namespace

TEST_CASE("explorerKeys: F2 = renameFile（!root && writable）")
{
    CHECK(explorerCommandForKey(key(Qt::Key_F2), baseState()) == QStringLiteral("renameFile"));
    auto root = baseState();
    root.isRoot = true;
    CHECK(explorerCommandForKey(key(Qt::Key_F2), root).isEmpty());
    auto readonly = baseState();
    readonly.writable = false;
    CHECK(explorerCommandForKey(key(Qt::Key_F2), readonly).isEmpty());
}

TEST_CASE("explorerKeys: Delete 按 trashable 分路，Shift+Delete 永久删")
{
    CHECK(explorerCommandForKey(key(Qt::Key_Delete), baseState()) == QStringLiteral("moveFileToTrash"));
    auto noTrash = baseState();
    noTrash.trashable = false;
    CHECK(explorerCommandForKey(key(Qt::Key_Delete), noTrash) == QStringLiteral("deleteFile"));
    CHECK(explorerCommandForKey(key(Qt::Key_Delete, Qt::ShiftModifier), baseState()) == QStringLiteral("deleteFile"));
    // Shift+Delete 不要求 trashable（基准 when 只挂 FilesExplorerFocus）。
    CHECK(explorerCommandForKey(key(Qt::Key_Delete, Qt::ShiftModifier), noTrash) == QStringLiteral("deleteFile"));
}

TEST_CASE("explorerKeys: 剪切/复制/粘贴/取消剪切")
{
    CHECK(explorerCommandForKey(key(Qt::Key_X, Qt::ControlModifier), baseState()) ==
          QStringLiteral("filesExplorer.cut"));
    CHECK(explorerCommandForKey(key(Qt::Key_C, Qt::ControlModifier), baseState()) ==
          QStringLiteral("filesExplorer.copy"));
    CHECK(explorerCommandForKey(key(Qt::Key_V, Qt::ControlModifier), baseState()) ==
          QStringLiteral("filesExplorer.paste"));

    // 根行不可 cut/copy（基准 ExplorerRootContext.toNegated()）。
    auto root = baseState();
    root.isRoot = true;
    CHECK(explorerCommandForKey(key(Qt::Key_X, Qt::ControlModifier), root).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_C, Qt::ControlModifier), root).isEmpty());
    // 只读不可 cut/paste（基准 ExplorerResourceWritableContext）。
    auto readonly = baseState();
    readonly.writable = false;
    CHECK(explorerCommandForKey(key(Qt::Key_X, Qt::ControlModifier), readonly).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_V, Qt::ControlModifier), readonly).isEmpty());

    // Escape 只在 cut 态触发 cancelCut（基准 ExplorerResourceCut）。
    auto cut = baseState();
    cut.cut = true;
    CHECK(explorerCommandForKey(key(Qt::Key_Escape), cut) == QStringLiteral("filesExplorer.cancelCut"));
    CHECK(explorerCommandForKey(key(Qt::Key_Escape), baseState()).isEmpty());
}

TEST_CASE("explorerKeys: Enter/Space 只对文件，Ctrl+Enter 不排目录")
{
    CHECK(explorerCommandForKey(key(Qt::Key_Return), baseState()) == QStringLiteral("explorer.openAndPassFocus"));
    CHECK(explorerCommandForKey(key(Qt::Key_Space), baseState()) ==
          QStringLiteral("filesExplorer.openFilePreserveFocus"));
    auto folder = baseState();
    folder.isFolder = true;
    CHECK(explorerCommandForKey(key(Qt::Key_Return), folder).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_Space), folder).isEmpty());
    // Ctrl+Enter = openToSide，when 只有 ExplorerFocus（目录上也触发，基准 fileCommands.ts:84）。
    CHECK(explorerCommandForKey(key(Qt::Key_Return, Qt::ControlModifier), folder) ==
          QStringLiteral("explorer.openToSide"));
    CHECK(explorerCommandForKey(key(Qt::Key_Return, Qt::ControlModifier), baseState()) ==
          QStringLiteral("explorer.openToSide"));
}

TEST_CASE("explorerKeys: 无聚焦资源全不触发")
{
    ExplorerKeyState none;
    CHECK(explorerCommandForKey(key(Qt::Key_F2), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_Delete), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_X, Qt::ControlModifier), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_C, Qt::ControlModifier), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_V, Qt::ControlModifier), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_Return), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_Space), none).isEmpty());
    CHECK(explorerCommandForKey(key(Qt::Key_Return, Qt::ControlModifier), none).isEmpty());
}

// ---- 集成段：真实文件树按键注入 → 命令效果（走完整 Workbench 装配）----
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/fileActions.contribution.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "ScintillaEditorWidget.h"

#include <QAbstractProxyModel>
#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

namespace ci = nextpilot::plotscope::commands;

namespace {

QApplication &app()
{
    static char arg0[] = "test_explorer_keys";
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

QVariant ctxValue(const QString &id) { return ci::contextKeyService().getValue(id); }

} // namespace

TEST_CASE("explorerKeys: 文件树按键注入驱动真实命令")
{
    (void)app();
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("hello.txt"));
    writeFile(filePath, "hello\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-keys-test");
    spec.displayName = QStringLiteral("Explorer Keys Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, dir.filePath(QStringLiteral("settings.json")), QString());
    wb.startup();

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    QAbstractItemModel *viewModel = tree->model();
    REQUIRE(viewModel != nullptr);

    // 选中 hello.txt 行（QFileSystemModel 异步填充：等到行出现）。
    QModelIndex fileIdx;
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && !fileIdx.isValid())
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (viewModel->canFetchMore(tree->rootIndex()))
            viewModel->fetchMore(tree->rootIndex());
        for (int r = 0; r < viewModel->rowCount(tree->rootIndex()); ++r)
        {
            const QModelIndex c = viewModel->index(r, 0, tree->rootIndex());
            if (viewModel->data(c, Qt::DisplayRole).toString() == QStringLiteral("hello.txt"))
                fileIdx = c;
        }
    }
    REQUIRE(fileIdx.isValid());
    tree->setCurrentIndex(fileIdx);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 40);

    // Ctrl+C：copy —— focused path 写入 context key，cut 标志为 false。
    QTest::keyClick(tree, Qt::Key_C, Qt::ControlModifier);
    CHECK(ctxValue(QStringLiteral("explorerResourceFocused")).toString() == filePath);
    CHECK(ctxValue(QStringLiteral("explorerResourceCopiedIsCut")).toBool() == false);
    CHECK(ctxValue(QStringLiteral("explorerResourceCut")).toBool() == false);

    // Ctrl+X：cut —— explorerResourceCut 置位（基准 Escape 的 when 条件）。
    QTest::keyClick(tree, Qt::Key_X, Qt::ControlModifier);
    CHECK(ctxValue(QStringLiteral("explorerResourceCut")).toBool() == true);
    CHECK(ctxValue(QStringLiteral("explorerResourceCopiedIsCut")).toBool() == true);

    // Escape：cancelCut —— 清剪切暂存，恢复复制语义（基准 setToCopy([], true)：暂存清空）。
    QTest::keyClick(tree, Qt::Key_Escape);
    CHECK(ctxValue(QStringLiteral("explorerResourceCut")).toBool() == false);
    CHECK(ctxValue(QStringLiteral("explorerResourceCopiedIsCut")).toBool() == false);

    // Ctrl+C（重新复制）+ Ctrl+V：paste → 增量命名出 "hello copy.txt"。
    QTest::keyClick(tree, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(tree, Qt::Key_V, Qt::ControlModifier);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
    CHECK(QFile::exists(dir.filePath(QStringLiteral("hello copy.txt"))));
    // 源保留：复制粘贴不删源。
    CHECK(QFile::exists(filePath));

    // Enter：openAndPassFocus → 打开编辑器（降级为普通打开，登记 gap）。
    tree->setCurrentIndex(fileIdx);
    QTest::keyClick(tree, Qt::Key_Return);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    CHECK(wb.findChild<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>() != nullptr);
}
