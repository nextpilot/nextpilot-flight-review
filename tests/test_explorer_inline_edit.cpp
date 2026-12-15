// [E3 ⑥] inline 编辑验收（对位基准 InlineEditInputBox：行内输入、默认选中 basename、
// Enter 提交 / Escape 取消、输入即换图标、滚动取消）。rename / newFile / newFolder
// 全部走树内编辑器；交互经真实 QKeyEvent 注入（走 QAbstractItemView 事件过滤链）。

#include "platform/commands/common/commands.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/files/browser/explorerViewlet.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QLineEdit>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

#include "doctest_compat.h"

namespace files = nextpilot::plotscope::workbench::files;

namespace {

QApplication &app()
{
    static char arg0[] = "test_explorer_inline_edit";
    static char *argv[] = {arg0};
    static int argc = 1;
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

QLineEdit *inlineInput(QTreeView *tree)
{
    return tree->viewport()->findChild<QLineEdit *>(QStringLiteral("explorerInlineEdit.input"));
}

// 编辑器移除走 setIndexWidget(nullptr) → deleteLater()；DeferredDelete 事件需要
// 显式泵送（真实 GUI 事件循环必然处理，测试循环逐事件模拟同语义）。
void drain()
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

} // namespace

TEST_CASE("inlineEdit: rename 行内输入——默认选中 basename；Enter 提交；Escape 取消")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir; // settings.json 不落工作区（避免污染树行数断言）
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());
    const QString ws = dir.path();
    writeFile(ws + QStringLiteral("/F.txt"), "f\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("inline-edit-test");
    spec.displayName = QStringLiteral("InlineEdit Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    QAbstractItemModel *model = tree->model();
    const QModelIndex root = tree->rootIndex();
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && model->rowCount(root) < 1)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (model->canFetchMore(root))
            model->fetchMore(root);
    }
    REQUIRE(model->rowCount(root) >= 1);

    auto *view = files::activeExplorerView();
    REQUIRE(view != nullptr);

    // ---- 默认选中 basename（对位基准 selectBaseName）：F.txt → 选中 "F"。----
    view->startInlineRename(ws + QStringLiteral("/F.txt"));
    QLineEdit *edit = inlineInput(tree);
    REQUIRE(edit != nullptr);
    CHECK(edit->text() == QStringLiteral("F.txt"));
    CHECK(edit->selectedText() == QStringLiteral("F"));

    // ---- Enter 提交：改名为 G.txt（走 QAbstractItemView 事件过滤 → commitData）----
    edit->setText(QStringLiteral("G.txt"));
    QTest::keyClick(edit, Qt::Key_Return);
    drain();
    CHECK(inlineInput(tree) == nullptr); // 编辑器关闭
    CHECK_FALSE(QFile::exists(ws + QStringLiteral("/F.txt")));
    CHECK(QFile::exists(ws + QStringLiteral("/G.txt")));

    // ---- Escape 取消（基准 revert 口径）：不落盘。----
    view->startInlineRename(ws + QStringLiteral("/G.txt"));
    edit = inlineInput(tree);
    REQUIRE(edit != nullptr);
    edit->setText(QStringLiteral("H.txt"));
    QTest::keyClick(edit, Qt::Key_Escape);
    drain();
    CHECK(inlineInput(tree) == nullptr);
    CHECK(QFile::exists(ws + QStringLiteral("/G.txt")));
    CHECK_FALSE(QFile::exists(ws + QStringLiteral("/H.txt")));
}

TEST_CASE("inlineEdit: create 行内输入——Enter 创建文件/目录；滚动取消不落盘")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir; // settings.json 不落工作区（避免污染树行数断言）
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());
    const QString ws = dir.path();
    writeFile(ws + QStringLiteral("/seed.txt"), "s\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("inline-create-test");
    spec.displayName = QStringLiteral("InlineCreate Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    QAbstractItemModel *model = tree->model();
    const QModelIndex root = tree->rootIndex();
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && model->rowCount(root) < 1)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (model->canFetchMore(root))
            model->fetchMore(root);
    }
    REQUIRE(model->rowCount(root) >= 1);

    auto *view = files::activeExplorerView();
    REQUIRE(view != nullptr);

    // ---- newFile：Enter 创建空文件。----
    view->startInlineCreateFile(ws);
    QLineEdit *edit = inlineInput(tree);
    REQUIRE(edit != nullptr);
    CHECK(edit->text() == QStringLiteral("新文件.txt"));
    edit->setText(QStringLiteral("made.txt"));
    QTest::keyClick(edit, Qt::Key_Return);
    drain();
    CHECK(QFile::exists(ws + QStringLiteral("/made.txt")));

    // ---- newFolder：Enter 创建目录。----
    view->startInlineCreateFolder(ws);
    edit = inlineInput(tree);
    REQUIRE(edit != nullptr);
    edit->setText(QStringLiteral("made_dir"));
    QTest::keyClick(edit, Qt::Key_Return);
    drain();
    CHECK(QDir(ws + QStringLiteral("/made_dir")).exists());

    // ---- 滚动取消（基准 scroll-cancel）：编辑中滚动 → 编辑器关闭、不落盘。----
    view->startInlineCreateFolder(ws);
    edit = inlineInput(tree);
    REQUIRE(edit != nullptr);
    edit->setText(QStringLiteral("never_dir"));
    // offscreen/CI Debug 下视口未 layout 时 scrollbar range 恒 0，setValue(1) 被
    // clamp、不发 valueChanged，编辑器残留。被测行为是容器的
    // "滚动条 valueChanged → revert" 钩子而非 range 计算本身——直接驱动同一
    // 信号通道（setRange + setValue），与真实滚动到达同一 handler。
    tree->verticalScrollBar()->setRange(0, 10);
    tree->verticalScrollBar()->setValue(1);
    drain();
    CHECK(inlineInput(tree) == nullptr);
    CHECK_FALSE(QDir(ws + QStringLiteral("/never_dir")).exists());
}
