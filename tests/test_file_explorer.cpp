#include "FileExplorerContribution.h"
#include "FileExplorerView.h"
#include "ProductConfiguration.h"
#include "TextEditorProvider.h"
#include "TextFileEditor.h"
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "IEditorService.h"
#include "MinimalBuiltins.h"
#include "parts/editor/EditorPart.h"
#include "workbench/common/contributions/ContributionParser.h"
#include "workbench/common/editor/IEditorInput.h"
#include "workbench/common/editor/IEditorProvider.h"
#include "workbench/common/views/ViewRegistry.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QLabel>
#include <QPlainTextEdit>
#include <QShortcut>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTreeView>

#include <cstdio>
#include <memory>

namespace {

int g_failed = 0;

// 跨视图同步有 150ms 防抖：断言前把事件循环推到定时器到点。
void waitForSync(int timeoutMs = 800)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);                                                        \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

class RejectingProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &) const override { return false; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &, QWidget *) override { return nullptr; }
};

class AcceptingProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &, QWidget *) override { return nullptr; }
};

// 壳侧多实例契约用的桩 provider：不走任何业务，只数调用次数并给出可区分视图。
// 输入/视图都按 IEditorInput 边界实现，用来钉住 EditorService 的「createInput 一次、
// createView 每多一组一次」语义，业务 provider 是否接入不影响这条。
class StubSharedInput final : public nextpilot::plotscope::workbench::IEditorInput
{
public:
    explicit StubSharedInput(const nextpilot::plotscope::workbench::ResourceRef &ref) : m_ref(ref) {}
    nextpilot::plotscope::workbench::ResourceRef resource() const override { return m_ref; }

private:
    nextpilot::plotscope::workbench::ResourceRef m_ref;
};

class SharedStubProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &, QWidget *) override { return nullptr; }

    std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput>
    createInput(const nextpilot::plotscope::workbench::ResourceRef &ref) override
    {
        ++inputCalls;
        return std::make_shared<StubSharedInput>(ref);
    }
    QWidget *createView(const std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput> &input,
                        const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent) override
    {
        Q_UNUSED(ref);
        ++viewCalls;
        return input ? new QLabel(QStringLiteral("stub view"), parent) : nullptr;
    }

    int inputCalls = 0;
    int viewCalls = 0;
};

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    CHECK(file.open(QIODevice::WriteOnly));
    file.write(content);
    file.close();
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString textPath = dir.filePath(QStringLiteral("hello.txt"));
    const QString binaryPath = dir.filePath(QStringLiteral("image.bin"));
    const QString missingPath = dir.filePath(QStringLiteral("missing.txt"));
    const QString largePath = dir.filePath(QStringLiteral("large.txt"));
    const QString dirtyAPath = dir.filePath(QStringLiteral("dirty-a.txt"));
    const QString dirtyBPath = dir.filePath(QStringLiteral("dirty-b.txt"));
    writeFile(textPath, QByteArray("hello file explorer\n"));
    writeFile(dirtyAPath, QByteArray("a\n"));
    writeFile(dirtyBPath, QByteArray("b\n"));
    writeFile(binaryPath, QByteArray("\x00\x01\x02", 3));
    {
        QFile large(largePath);
        CHECK(large.open(QIODevice::WriteOnly));
        CHECK(large.resize(5LL * 1024 * 1024 + 1));
    }

    // canOpen 是否在推荐链路生效：selector 命中但 canOpen=false 的声明不能抢走文件。
    {
        using namespace nextpilot::plotscope::workbench;
        ViewRegistry registry;
        ContributesDoc doc;
        doc.owner = QStringLiteral("test.rejecting");
        ContributedCustomEditor editor;
        editor.viewType = QStringLiteral("test.rejecting.editor");
        editor.displayName = QStringLiteral("拒收");
        editor.priority = 50;
        editor.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        ContributedCustomEditor fallback;
        fallback.viewType = QStringLiteral("test.fallback.editor");
        fallback.displayName = QStringLiteral("低优先级");
        fallback.priority = 0;
        fallback.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        ContributedCustomEditor custom;
        custom.viewType = QStringLiteral("test.custom.editor");
        custom.displayName = QStringLiteral("高优先级");
        custom.priority = 10;
        custom.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        doc.customEditors << editor << fallback << custom;
        CHECK(registry.declare(doc, doc.owner));
        RejectingProvider rejecting;
        AcceptingProvider low;
        AcceptingProvider high;
        CHECK(registry.registerEditorProvider(editor.viewType, &rejecting, doc.owner) != nullptr);
        CHECK(registry.registerEditorProvider(fallback.viewType, &low, doc.owner) != nullptr);
        CHECK(registry.registerEditorProvider(custom.viewType, &high, doc.owner) != nullptr);
        ResourceRef text{QStringLiteral("/tmp/a.txt"), QStringLiteral("text/plain"), QStringLiteral("a.txt")};
        CHECK(registry.editorViewTypeFor(text) == custom.viewType);
    }

    // provider 选型：文件必须存在且是普通文件；扩展名可判定的纯文本直接接。
    {
        nextpilot::plotscope::workbench::files::TextEditorProvider provider;
        CHECK(!provider.canOpen(nextpilot::plotscope::workbench::ResourceRef{missingPath, QStringLiteral("text/plain"),
                                                                             QStringLiteral("missing.txt")}));
        CHECK(provider.canOpen(nextpilot::plotscope::workbench::ResourceRef{textPath, QStringLiteral("text/plain"),
                                                                            QStringLiteral("hello.txt")}));

        QWidget host;
        auto *first =
            provider.createEditor(nextpilot::plotscope::workbench::ResourceRef{textPath, QStringLiteral("text/plain"),
                                                                               QStringLiteral("hello.txt")},
                                  &host);
        auto *second =
            provider.createEditor(nextpilot::plotscope::workbench::ResourceRef{textPath, QStringLiteral("text/plain"),
                                                                               QStringLiteral("hello.txt")},
                                  &host);
        // 新契约：同一资源的第二次打开是共享模型的另一个视图，不再是同一个控件。
        CHECK(first != nullptr);
        CHECK(second != nullptr);
        CHECK(first != second);
    }

    // 输入类型不符：createView 用 dynamic_cast 拒绝，不落到 static_cast 的 UB。
    {
        class ForeignInput final : public nextpilot::plotscope::workbench::IEditorInput
        {
        public:
            explicit ForeignInput(const nextpilot::plotscope::workbench::ResourceRef &ref) : m_ref(ref) {}
            nextpilot::plotscope::workbench::ResourceRef resource() const override { return m_ref; }

        private:
            nextpilot::plotscope::workbench::ResourceRef m_ref;
        };
        nextpilot::plotscope::workbench::files::TextEditorProvider provider;
        QWidget host;
        const nextpilot::plotscope::workbench::ResourceRef ref{textPath, QStringLiteral("text/plain"),
                                                               QStringLiteral("hello.txt")};
        const auto own = provider.createInput(ref);
        CHECK(own != nullptr);
        CHECK(provider.createView(own, ref, &host) != nullptr);
        auto foreign = std::make_shared<ForeignInput>(ref);
        CHECK(provider.createView(foreign, ref, &host) == nullptr);
    }

    // 文本页保存：两页同时脏时保存一页，聚合脏态仍为 true；全部保存后才回调 false。
    {
        nextpilot::plotscope::workbench::files::TextEditorProvider provider;
        QWidget host;
        auto *first = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(
            provider.createEditor(nextpilot::plotscope::workbench::ResourceRef{dirtyAPath, QStringLiteral("text/plain"),
                                                                               QStringLiteral("dirty-a.txt")},
                                  &host));
        auto *second = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(
            provider.createEditor(nextpilot::plotscope::workbench::ResourceRef{dirtyBPath, QStringLiteral("text/plain"),
                                                                               QStringLiteral("dirty-b.txt")},
                                  &host));
        CHECK(first != nullptr);
        CHECK(second != nullptr);

        QList<bool> dirtyEvents;
        provider.setDirtyCallback([&dirtyEvents](bool dirty) { dirtyEvents.append(dirty); });
        CHECK(!provider.isDirty());

        if (first && second)
        {
            first->setPlainText(QStringLiteral("a2\n"));
            CHECK(provider.isDirty());
            second->setPlainText(QStringLiteral("b2\n"));
            CHECK(provider.isDirty());

            // 保存只走一条通知链：单次保存只广播一次脏态。
            const int beforeSave = dirtyEvents.size();
            CHECK(first->save());
            CHECK(dirtyEvents.size() == beforeSave + 1);
            CHECK(provider.isDirty());
            CHECK(!dirtyEvents.isEmpty() && dirtyEvents.last());
            CHECK(second->save());
            CHECK(!provider.isDirty());
            CHECK(!dirtyEvents.isEmpty() && !dirtyEvents.last());

            QFile firstFile(dirtyAPath);
            CHECK(firstFile.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(firstFile.readAll()) == QStringLiteral("a2\n"));
        }
    }

    nextpilot::plotscope::product::ProductConfiguration spec;
    spec.id = QStringLiteral("file-explorer-test");
    spec.displayName = QStringLiteral("File Explorer Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    // 走真实 minimal 入口同款 registrar，而不是测试手工注册：删掉入口装配测试会红。
    nextpilot::plotscope::workbench::WorkbenchStarter starter(
        spec, dir.filePath(QStringLiteral("settings.json")), QString(),
        nextpilot::plotscope::workbench::registerMinimalBuiltinExtensions);
    starter.startup();

    auto *workbench = starter.workbench();
    CHECK(workbench != nullptr);
    CHECK(workbench->workspaceFolder() == dir.path());
    CHECK(
        workbench->viewRegistry()->viewsIn(nextpilot::plotscope::workbench::files::fileExplorerContainerId()).size() ==
        1);

    bool activityFound = false;
    for (const auto &container :
         workbench->viewRegistry()->containersOf(nextpilot::plotscope::workbench::files::fileExplorerOwner()))
        if (container.id == nextpilot::plotscope::workbench::files::fileExplorerActivityId())
            activityFound = true;
    CHECK(activityFound);

    auto *tree = workbench->findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    CHECK(tree != nullptr);
    QFileSystemModel *model = nullptr;
    if (tree)
        model = qobject_cast<QFileSystemModel *>(tree->model());
    CHECK(model != nullptr);
    if (model)
    {
        CHECK(model->rootPath() == dir.path());
        const QModelIndex root = tree->rootIndex();
        // QFileSystemModel 异步填充目录：Windows CI 上转一次事件循环不够，
        // rowCount 仍可能是 0。按 test_gui 的宽限期写法等到有子项，超时仍走原断言。
        QElapsedTimer waiter;
        waiter.start();
        while (waiter.elapsed() < 2000 && model->rowCount(root) < 1)
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            while (model->canFetchMore(root))
                model->fetchMore(root);
        }
        CHECK(model->rowCount(root) >= 1);
    }

    auto *view = workbench->findChild<nextpilot::plotscope::workbench::files::FileExplorerView *>(
        QStringLiteral("workbench.explorer.fileView"));
    CHECK(view != nullptr);
    if (view)
    {
        CHECK(view->rootPath() == dir.path());
        CHECK(view->openFile(textPath));
        auto *text = workbench->findChild<QPlainTextEdit *>(QStringLiteral("workbench.editor.text"));
        CHECK(text != nullptr);
        if (text)
        {
            CHECK(text->toPlainText().contains(QStringLiteral("hello file explorer")));
            text->selectAll();
            text->insertPlainText(QStringLiteral("hello saved\n"));
            CHECK(text->document()->isModified());
            // 编辑器的快捷键不止一个（基类有查找/替换，子类有保存），按 Save 键位挑。
            QShortcut *saveShortcut = nullptr;
            for (auto *shortcut : text->findChildren<QShortcut *>())
                if (shortcut->key() == QKeySequence(QKeySequence::Save))
                    saveShortcut = shortcut;
            CHECK(saveShortcut != nullptr);
            if (saveShortcut)
                saveShortcut->activated();
            QCoreApplication::processEvents();

            QFile saved(textPath);
            CHECK(saved.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(saved.readAll()) == QStringLiteral("hello saved\n"));
            CHECK(!text->document()->isModified());
        }

        CHECK(view->openFile(largePath));
        nextpilot::plotscope::workbench::files::TextFileEditor *largeEditor = nullptr;
        for (auto *widget : workbench->findChildren<QPlainTextEdit *>())
            if (auto *editor = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(widget))
                if (editor->filePath() == largePath)
                    largeEditor = editor;
        CHECK(largeEditor != nullptr);
        if (largeEditor)
        {
            CHECK(largeEditor->isReadOnly());
            CHECK(largeEditor->toPlainText().contains(QStringLiteral("文件过大")));
        }

        QSignalSpy messages(workbench, &nextpilot::plotscope::workbench::Workbench::messageAppended);
        CHECK(!view->openFile(binaryPath));
        CHECK(messages.count() >= 1);
        bool sourceFound = false;
        for (const auto &args : messages)
            if (args.at(1).toString() == QStringLiteral("file-explorer"))
                sourceFound = true;
        CHECK(sourceFound);
    }

    // 同文档多视图：同一文件在两组各开一份，模型共享（编辑互见、保存一次落盘、关一个留一个）。
    if (auto *part = workbench->editorPart())
    {
        using nextpilot::plotscope::workbench::ResourceRef;
        const ResourceRef ref{textPath, QStringLiteral("text/plain"), QStringLiteral("hello.txt")};
        const QString viewType = nextpilot::plotscope::workbench::files::textEditorViewType();
        // 同一性只认 uri+mime：同资源换标题仍视为同一个输入。
        CHECK(ref == (ResourceRef{textPath, QStringLiteral("text/plain"), QStringLiteral("另一个标题")}));

        CHECK(part->setActiveGroup(0));
        QWidget *firstView = workbench->editorService()->openEditor(viewType, ref);
        CHECK(firstView != nullptr);
        CHECK(part->splitGroup());
        QWidget *secondView = workbench->editorService()->openEditor(viewType, ref);
        CHECK(secondView != nullptr);
        CHECK(secondView != firstView);
        CHECK(part->groupCount() == 2);
        CHECK(part->groupIndexOfContent(firstView) == 0);
        CHECK(part->groupIndexOfContent(secondView) == 1);

        auto *firstEdit = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(firstView);
        auto *secondEdit = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(secondView);
        CHECK(firstEdit != nullptr && secondEdit != nullptr);
        if (firstEdit && secondEdit)
        {
            firstEdit->setPlainText(QStringLiteral("shared edit\n"));
            waitForSync();
            CHECK(secondEdit->toPlainText().contains(QStringLiteral("shared edit")));
            CHECK(secondEdit->document()->isModified());
            // 保存一次即落盘：两个视图看到的是同一份内容。
            CHECK(firstEdit->save());
            QFile sharedFile(textPath);
            CHECK(sharedFile.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(sharedFile.readAll()).contains(QStringLiteral("shared edit")));
            // 读完就关句柄：Windows 上 QSaveFile 的 commit 会因文件仍被打开而失败。
            sharedFile.close();
            CHECK(!secondEdit->document()->isModified());

            // 选区保留：另一视图先选中前 5 个字符，编辑本视图后选区仍在。
            QTextCursor select(secondEdit->document());
            select.setPosition(0);
            select.setPosition(5, QTextCursor::KeepAnchor);
            secondEdit->setTextCursor(select);
            firstEdit->moveCursor(QTextCursor::End);
            firstEdit->insertPlainText(QStringLiteral("typing-marker\n"));
            waitForSync();
            CHECK(secondEdit->toPlainText().contains(QStringLiteral("typing-marker")));
            CHECK(secondEdit->textCursor().anchor() == 0);
            CHECK(secondEdit->textCursor().position() == 5);

            // 撤销栈还在：另一视图能 undo 掉这次同步来的改动，结果同步回本视图。
            CHECK(secondEdit->document()->isUndoAvailable());
            secondEdit->undo();
            waitForSync();
            CHECK(!secondEdit->toPlainText().contains(QStringLiteral("typing-marker")));
            CHECK(!firstEdit->toPlainText().contains(QStringLiteral("typing-marker")));

            // 关掉组 1 的那个视图：组 1 回收，组 0 的视图仍可编辑，共享模型还在。
            // 归属在关闭前确认；关掉后 secondView 已销毁，不再拿它查组。
            CHECK(part->groupIndexOfContent(secondView) == 1);
            CHECK(part->setActiveGroup(1));
            CHECK(part->closeCurrent());
            CHECK(part->groupCount() == 1);
            CHECK(part->groupIndexOfContent(firstView) == 0);

            firstEdit->selectAll();
            firstEdit->insertPlainText(QStringLiteral("after close\n"));
            CHECK(firstEdit->document()->isModified());
            CHECK(firstEdit->save());
            QFile closedFile(textPath);
            CHECK(closedFile.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(closedFile.readAll()).contains(QStringLiteral("after close")));
        }
    }

    // 壳侧多实例契约：同一资源在两组各开一份时输入只建一次、视图各建一次；
    // 关闭后视图销毁，再打开重新建输入（不沿用旧模型）。这里只用桩 provider，不涉及业务画布。
    if (auto *part = workbench->editorPart())
    {
        using namespace nextpilot::plotscope::workbench;
        ViewRegistry *registry = workbench->viewRegistry();
        ContributesDoc stubDoc;
        stubDoc.owner = QStringLiteral("test.shared.editor");
        ContributedCustomEditor stub;
        stub.viewType = QStringLiteral("test.shared.editor.stub");
        stub.displayName = QStringLiteral("多实例桩");
        stub.priority = 98;
        stub.selector << ContributedEditorSelector{QStringLiteral("application/x-test-stub"), QString()};
        stubDoc.customEditors << stub;
        CHECK(registry->declare(stubDoc, stubDoc.owner));
        // 测试进程内不回收：视图回调借用 provider，提前析构会悬空。
        auto *stubProvider = new SharedStubProvider;
        CHECK(registry->registerEditorProvider(stub.viewType, stubProvider, stubDoc.owner) != nullptr);

        const ResourceRef stubRef{QStringLiteral("test://shared-doc"), QStringLiteral("application/x-test-stub"),
                                  QStringLiteral("共享文档")};
        CHECK(part->setActiveGroup(0));
        QWidget *viewA = workbench->editorService()->openEditor(stub.viewType, stubRef);
        CHECK(viewA != nullptr);
        CHECK(stubProvider->inputCalls == 1);
        CHECK(stubProvider->viewCalls == 1);

        CHECK(part->splitGroup());
        QWidget *viewB = workbench->editorService()->openEditor(stub.viewType, stubRef);
        CHECK(viewB != nullptr);
        CHECK(viewB != viewA);
        // 第二份视图走 createView，不重复建输入。
        CHECK(stubProvider->inputCalls == 1);
        CHECK(stubProvider->viewCalls == 2);
        CHECK(part->groupIndexOfContent(viewB) != part->groupIndexOfContent(viewA));

        // 同一组再开一次：聚焦已有页签，不新造视图。
        QWidget *again = workbench->editorService()->openEditor(stub.viewType, stubRef);
        CHECK(again == viewB);
        CHECK(stubProvider->viewCalls == 2);

        // 两组都关掉（页签关掉后控件可能只是隐藏、未销毁），再打开要重新建输入——
        // 壳按「还在不在组里」判断，不按控件是否销毁判断。
        CHECK(part->setActiveGroup(part->groupIndexOfContent(viewA)));
        CHECK(part->closeCurrent());
        CHECK(part->setActiveGroup(part->groupIndexOfContent(viewB)));
        CHECK(part->closeCurrent());
        waitForSync();
        CHECK(part->setActiveGroup(0));
        QWidget *reopened = workbench->editorService()->openEditor(stub.viewType, stubRef);
        CHECK(reopened != nullptr);
        CHECK(stubProvider->inputCalls == 2);
        CHECK(stubProvider->viewCalls == 3);
    }

    // 缓存键带 viewType：同一资源换一家 provider，不复用上一家的模型与视图。
    if (auto *part = workbench->editorPart())
    {
        using namespace nextpilot::plotscope::workbench;
        ViewRegistry *registry = workbench->viewRegistry();
        ContributesDoc doc;
        doc.owner = QStringLiteral("test.second.editor");
        ContributedCustomEditor second;
        second.viewType = QStringLiteral("test.second.editor.text");
        second.displayName = QStringLiteral("第二文本");
        second.priority = 99;
        second.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        doc.customEditors << second;
        CHECK(registry->declare(doc, doc.owner));
        // 测试进程内不回收：视图的回调借用 provider，提前析构会造成悬空。
        auto *secondProvider = new nextpilot::plotscope::workbench::files::TextEditorProvider;
        CHECK(registry->registerEditorProvider(second.viewType, secondProvider, doc.owner) != nullptr);

        const ResourceRef shared{textPath, QStringLiteral("text/plain"), QStringLiteral("hello.txt")};
        CHECK(part->setActiveGroup(0));
        QWidget *first = workbench->editorService()->openEditor(
            nextpilot::plotscope::workbench::files::textEditorViewType(), shared);
        CHECK(first != nullptr);
        CHECK(part->splitGroup());
        QWidget *secondView = workbench->editorService()->openEditor(second.viewType, shared);
        CHECK(secondView != nullptr);
        CHECK(secondView != first);

        auto *firstEdit = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(first);
        auto *secondEdit = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(secondView);
        CHECK(firstEdit != nullptr && secondEdit != nullptr);
        if (firstEdit && secondEdit)
        {
            firstEdit->selectAll();
            firstEdit->insertPlainText(QStringLiteral("only in first\n"));
            waitForSync();
            // 两家 provider 各自的模型：不跨 provider 同步。
            CHECK(!secondEdit->toPlainText().contains(QStringLiteral("only in first")));
        }
    }

    return g_failed == 0 ? 0 : 1;
}
