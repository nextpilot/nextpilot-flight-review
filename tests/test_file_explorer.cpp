#include "explorerFileContrib.h"
#include "explorerViewlet.h"
#include "explorerViewlet.h"
#include "product.h"
#include "workbench/contrib/files/browser/editors/textFileEditor.h"
#include "ScintillaEditorWidget.h"
#include "workbench.h"
#include "workbench/services/editor/common/editorService.h"
#include "parts/editor/editorPart.h"
#include "workbench/common/contributions.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/configuration/common/configurationService.h"

#include <QAbstractProxyModel>
#include <QApplication>
#include <QStandardItemModel>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QLabel>
#include <QShortcut>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTreeView>

#include <cstdio>
#include <memory>

#include "Scintilla.h"

#include "doctest_compat.h"

namespace {

// 跨视图同步有 150ms 防抖：断言前把事件循环推到定时器到点。
void waitForSync(int timeoutMs = 800)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

class RejectingProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &) const override { return false; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &, QWidget *) override
    {
        return nullptr;
    }
};

class AcceptingProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &, QWidget *) override
    {
        return nullptr;
    }
};

// 壳侧多实例契约用的桩 provider：不走任何业务，只数调用次数并给出可区分视图。
// 输入/视图都按 EditorInput 边界实现，用来钉住 EditorService 的「createInput 一次、
// createView 每多一组一次」语义，业务 provider 是否接入不影响这条。
class StubSharedInput final : public nextpilot::plotscope::workbench::EditorInput
{
public:
    explicit StubSharedInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) : m_ref(ref) {}
    nextpilot::plotscope::workbench::IResourceEditorInput resource() const override { return m_ref; }

private:
    nextpilot::plotscope::workbench::IResourceEditorInput m_ref;
};

class SharedStubProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &, QWidget *) override
    {
        return nullptr;
    }

    std::shared_ptr<nextpilot::plotscope::workbench::EditorInput>
    createInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override
    {
        ++inputCalls;
        return std::make_shared<StubSharedInput>(ref);
    }
    QWidget *createView(const std::shared_ptr<nextpilot::plotscope::workbench::EditorInput> &input,
                        const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override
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

TEST_CASE("test file explorer")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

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

    // 1:1 选型裁决：selector 命中后只看 priority 三档；canOpen=false 也不让位（canOpen 不是选型依据）。
    {
        using namespace nextpilot::plotscope::workbench;
        EditorResolverService resolver;
        IExtensionContributions doc;
        doc.owner = QStringLiteral("test.priority");
        IWebviewEditor builtin;
        builtin.viewType = QStringLiteral("test.builtin.editor");
        builtin.displayName = QStringLiteral("内置兜底");
        builtin.priority = QStringLiteral("builtin");
        builtin.selector << ContributedEditorSelector{QString(), QString(), QStringLiteral("file")};
        IWebviewEditor option;
        option.viewType = QStringLiteral("test.option.editor");
        option.displayName = QStringLiteral("可选");
        option.priority = QStringLiteral("option");
        option.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        IWebviewEditor takeover;
        takeover.viewType = QStringLiteral("test.default.editor");
        takeover.displayName = QStringLiteral("默认接管");
        takeover.priority = QStringLiteral("default");
        takeover.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        doc.customEditors << builtin << option << takeover;
        CHECK(resolver.validate(doc, doc.owner));
        resolver.declare(doc, doc.owner);
        AcceptingProvider builtinProvider;
        AcceptingProvider optionProvider;
        RejectingProvider rejecting;
        CHECK(resolver.registerEditor(builtin.viewType, &builtinProvider, doc.owner) != nullptr);
        CHECK(resolver.registerEditor(option.viewType, &optionProvider, doc.owner) != nullptr);
        CHECK(resolver.registerEditor(takeover.viewType, &rejecting, doc.owner) != nullptr);
        const IResourceEditorInput text{QStringLiteral("/tmp/a.txt"), QStringLiteral("text/plain"),
                                        QStringLiteral("a.txt")};
        // default 抢过 builtin，option 不参与默认裁决。
        CHECK(resolver.resolveEditor(text) == takeover.viewType);
        // 候选顺序按基准 priorityToRank 降序：default → builtin → option，供 Reopen Editor With... 列。
        const QList<IWebviewEditor> editors = resolver.getEditors(text);
        REQUIRE(editors.size() == 3);
        CHECK(editors.at(0).viewType == takeover.viewType);
        CHECK(editors.at(1).viewType == builtin.viewType);
        CHECK(editors.at(2).viewType == option.viewType);
        // forceOpenAs：Reopen With 当场切到 option。
        CHECK(resolver.resolveEditor(text, option.viewType) == option.viewType);
        CHECK(resolver.resolveEditor(text, builtin.viewType) == builtin.viewType);
        // Windows 盘符不是 scheme："D:\..." 仍按 file 命中内置兜底（mime 留空，只走 scheme 这一路）。
        const IResourceEditorInput drivePath{QStringLiteral("D:\\tmp\\a.txt"), QString(), QStringLiteral("a.txt")};
        CHECK(resolver.resolveEditor(drivePath) == builtin.viewType);
    }

    // workbench.editorAssociations：用户钉住的编辑器优先于 priority；“default”退回内置。
    {
        using namespace nextpilot::plotscope::workbench;
        nextpilot::plotscope::configuration::ConfigurationService settings;
        nextpilot::plotscope::workbench::settings::ConfigurationService configuration(settings);
        EditorResolverService resolver;
        resolver.setConfigurationService(&configuration);
        IExtensionContributions doc;
        doc.owner = QStringLiteral("test.association");
        IWebviewEditor builtin;
        builtin.viewType = QStringLiteral("test.association.builtin");
        builtin.displayName = QStringLiteral("内置兜底");
        builtin.priority = QStringLiteral("builtin");
        builtin.selector << ContributedEditorSelector{QString(), QString(), QStringLiteral("file")};
        IWebviewEditor option;
        option.viewType = QStringLiteral("test.association.option");
        option.displayName = QStringLiteral("可选");
        option.priority = QStringLiteral("option");
        option.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        doc.customEditors << builtin << option;
        CHECK(resolver.validate(doc, doc.owner));
        resolver.declare(doc, doc.owner);
        AcceptingProvider builtinProvider;
        AcceptingProvider optionProvider;
        CHECK(resolver.registerEditor(builtin.viewType, &builtinProvider, doc.owner) != nullptr);
        CHECK(resolver.registerEditor(option.viewType, &optionProvider, doc.owner) != nullptr);
        const IResourceEditorInput text{QStringLiteral("/tmp/b.txt"), QStringLiteral("text/plain"),
                                        QStringLiteral("b.txt")};
        CHECK(resolver.resolveEditor(text) == builtin.viewType);
        CHECK(resolver.editorAssociationFor(text).isEmpty());
        // 钉住 option 后默认裁决改走关联，不再受 priority 限制。
        CHECK(resolver.setEditorAssociation(QStringLiteral("*.txt"), option.viewType));
        CHECK(resolver.editorAssociationFor(text) == option.viewType);
        CHECK(resolver.resolveEditor(text) == option.viewType);
        // 关联写的是用户层设置键，键名与基准一致。
        const QJsonObject associations = settings.value(QStringLiteral("workbench.editorAssociations")).toJsonObject();
        CHECK(associations.value(QStringLiteral("*.txt")).toString() == option.viewType);
        // “default” 退回默认编辑器本体（id==default）；本合成场景未注册默认编辑器，
        // 纯一比一下按基准返回 NONE（空），不再回落 Builtin 档。
        CHECK(resolver.setEditorAssociation(QStringLiteral("*.txt"), QStringLiteral("default")));
        CHECK(resolver.resolveEditor(text).isEmpty());
    }

    // provider 选型（Scintilla 是唯一 file 编辑器）：只按 scheme 接本地文件，不看是否存在；
    // 同资源第二次打开是共享模型的另一个视图。
    {
        nextpilot::plotscope::workbench::files::TextFileEditor provider(nullptr, nullptr, nullptr, nullptr, nullptr);
        CHECK(provider.canOpen(nextpilot::plotscope::workbench::IResourceEditorInput{
            missingPath, QStringLiteral("text/plain"), QStringLiteral("missing.txt")}));
        CHECK(provider.canOpen(nextpilot::plotscope::workbench::IResourceEditorInput{
            textPath, QStringLiteral("text/plain"), QStringLiteral("hello.txt")}));

        QWidget host;
        const nextpilot::plotscope::workbench::IResourceEditorInput ref{textPath, QStringLiteral("text/plain"),
                                                                        QStringLiteral("hello.txt")};
        QWidget *first = provider.createEditor(ref, &host);
        QWidget *second = provider.createEditor(ref, &host);
        // 同一资源的第二次打开是共享模型的另一个视图，不再是同一个控件。
        CHECK(first != nullptr);
        CHECK(second != nullptr);
        CHECK(first != second);
    }

    // 输入类型不符：createView 拒绝，不落到 static_cast 的 UB。
    {
        class ForeignInput final : public nextpilot::plotscope::workbench::EditorInput
        {
        public:
            explicit ForeignInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) : m_ref(ref) {}
            nextpilot::plotscope::workbench::IResourceEditorInput resource() const override { return m_ref; }

        private:
            nextpilot::plotscope::workbench::IResourceEditorInput m_ref;
        };
        nextpilot::plotscope::workbench::files::TextFileEditor provider(nullptr, nullptr, nullptr, nullptr, nullptr);
        QWidget host;
        const nextpilot::plotscope::workbench::IResourceEditorInput ref{textPath, QStringLiteral("text/plain"),
                                                                        QStringLiteral("hello.txt")};
        const auto own = provider.createInput(ref);
        CHECK(own != nullptr);
        CHECK(provider.createView(own, ref, &host) != nullptr);
        auto foreign = std::make_shared<ForeignInput>(ref);
        CHECK(provider.createView(foreign, ref, &host) == nullptr);
    }

    // 文本页保存：两页同时脏时保存一页，聚合脏态仍为 true；全部保存后才回调 false。
    {
        using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;
        using nextpilot::plotscope::workbench::files::TextFileEditor;
        TextFileEditor provider(nullptr, nullptr, nullptr, nullptr, nullptr);
        QWidget host;
        const nextpilot::plotscope::workbench::IResourceEditorInput aRef{dirtyAPath, QStringLiteral("text/plain"),
                                                                         QStringLiteral("dirty-a.txt")};
        const nextpilot::plotscope::workbench::IResourceEditorInput bRef{dirtyBPath, QStringLiteral("text/plain"),
                                                                         QStringLiteral("dirty-b.txt")};
        auto *first = static_cast<ScintillaEditorWidget *>(provider.createEditor(aRef, &host));
        auto *second = static_cast<ScintillaEditorWidget *>(provider.createEditor(bRef, &host));
        CHECK(first != nullptr);
        CHECK(second != nullptr);

        QList<bool> dirtyEvents;
        provider.setDirtyCallback([&dirtyEvents](bool dirty) { dirtyEvents.append(dirty); });
        CHECK(!provider.isDirty());

        if (first && second)
        {
            // 真实编辑路径：替换文档内容触发 SCN_SAVEPOINTLEFT → 脏态回调。
            const QByteArray a2("a2\n");
            first->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(a2.constData()));
            CHECK(provider.isDirty());
            const QByteArray b2("b2\n");
            second->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(b2.constData()));
            CHECK(provider.isDirty());

            // 保存只走一条通知链：单次保存只广播一次脏态。
            const int beforeSave = dirtyEvents.size();
            CHECK(provider.save(aRef));
            CHECK(dirtyEvents.size() == beforeSave + 1);
            CHECK(provider.isDirty());
            CHECK(!dirtyEvents.isEmpty() && dirtyEvents.last());
            CHECK(provider.save(bRef));
            CHECK(!provider.isDirty());
            CHECK(!dirtyEvents.isEmpty() && !dirtyEvents.last());

            QFile firstFile(dirtyAPath);
            CHECK(firstFile.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(firstFile.readAll()) == QStringLiteral("a2\n"));
        }
    }

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("file-explorer-test");
    spec.displayName = QStringLiteral("File Explorer Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    // 走真实 minimal 入口同款标准内置装配：删掉 files contribution 登记测试会红。
    nextpilot::plotscope::workbench::Workbench wb(spec, dir.filePath(QStringLiteral("settings.json")), QString());
    wb.startup();

    auto *workbench = &wb;
    CHECK(workbench != nullptr);
    CHECK(workbench->workspaceFolder() == dir.path());
    CHECK(
        workbench->viewsRegistry()->viewsIn(nextpilot::plotscope::workbench::files::fileExplorerContainerId()).size() ==
        1);

    bool activityFound = false;
    for (const auto &container :
         workbench->viewsRegistry()->containersOf(nextpilot::plotscope::workbench::files::fileExplorerOwner()))
        if (container.id == nextpilot::plotscope::workbench::files::fileExplorerActivityId())
            activityFound = true;
    CHECK(activityFound);

    auto *tree = workbench->findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    CHECK(tree != nullptr);
    // tree 挂 FileIconProxyModel（QIdentityProxyModel），底层才是 QFileSystemModel：
    // rootPath 取 sourceModel，rowCount/fetchMore 走 view 的 proxy index（rootIndex 已是 proxy index）。
    QAbstractItemModel *viewModel = tree ? tree->model() : nullptr;
    QFileSystemModel *model = qobject_cast<QFileSystemModel *>(viewModel);
    if (!model && viewModel)
    {
        auto *proxy = qobject_cast<QAbstractProxyModel *>(viewModel);
        if (proxy)
            model = qobject_cast<QFileSystemModel *>(proxy->sourceModel());
    }
    CHECK(model != nullptr);
    CHECK(viewModel != nullptr);
    if (model && viewModel)
    {
        CHECK(model->rootPath() == dir.path());
        const QModelIndex root = tree->rootIndex();
        // QFileSystemModel 异步填充目录：Windows CI 上转一次事件循环不够，
        // rowCount 仍可能是 0。按 test_gui 的宽限期写法等到有子项，超时仍走原断言。
        QElapsedTimer waiter;
        waiter.start();
        while (waiter.elapsed() < 2000 && viewModel->rowCount(root) < 1)
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            while (viewModel->canFetchMore(root))
                viewModel->fetchMore(root);
        }
        CHECK(viewModel->rowCount(root) >= 1);
    }

    auto *view = workbench->findChild<nextpilot::plotscope::workbench::files::ExplorerViewPaneContainer *>(
        QStringLiteral("workbench.explorer.fileView"));
    CHECK(view != nullptr);
    if (view)
    {
        CHECK(view->rootPath() == dir.path());
        CHECK(view->openFile(textPath));
        auto *text = workbench->findChild<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>();
        CHECK(text != nullptr);
        if (text)
        {
            CHECK(text->content().contains(QByteArray("hello file explorer")));
            text->send(SCI_SELECTALL);
            const QByteArray replacement("hello saved\n");
            text->send(SCI_REPLACESEL, 0, reinterpret_cast<sptr_t>(replacement.constData()));
            // 保存统一走中央命令 workbench.action.files.save：按聚焦编辑器路由到
            // provider.save，不再依赖控件自装的 QShortcut。
            text->setFocus();
            QString saveError;
            CHECK(workbench->invokeCommand(QStringLiteral("workbench.action.files.save"), &saveError));
            QCoreApplication::processEvents();

            QFile saved(textPath);
            CHECK(saved.open(QIODevice::ReadOnly | QIODevice::Text));
            CHECK(QString::fromUtf8(saved.readAll()) == QStringLiteral("hello saved\n"));
        }

        CHECK(view->openFile(largePath));
        nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *largeEditor = nullptr;
        for (auto *candidate :
             workbench->findChildren<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>())
            if (candidate->resource().resource == largePath)
                largeEditor = candidate;
        CHECK(largeEditor != nullptr);
        if (largeEditor)
        {
            // 对位基准 TextFileEditor：超限文件只读，并在文档里写明原因。
            CHECK(largeEditor->send(SCI_GETREADONLY) == 1);
            CHECK(largeEditor->content().contains(QByteArray("文件过大")));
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
        using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;
        using nextpilot::plotscope::workbench::IResourceEditorInput;
        const IResourceEditorInput ref{textPath, QStringLiteral("text/plain"), QStringLiteral("hello.txt")};
        const QString viewType = QStringLiteral("default");
        // 同一性只认 uri+mime：同资源换标题仍视为同一个输入。
        CHECK(ref == (IResourceEditorInput{textPath, QStringLiteral("text/plain"), QStringLiteral("另一个标题")}));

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

        auto *firstEdit = dynamic_cast<ScintillaEditorWidget *>(firstView);
        auto *secondEdit = dynamic_cast<ScintillaEditorWidget *>(secondView);
        CHECK(firstEdit != nullptr && secondEdit != nullptr);
        if (firstEdit && secondEdit)
        {
            // 编辑视图 1：文末插入文本，防抖到点后视图 2 看到同一份内容。
            const QByteArray appended("shared-edit\n");
            firstEdit->send(SCI_INSERTTEXT, static_cast<uptr_t>(firstEdit->send(SCI_GETLENGTH)),
                            reinterpret_cast<sptr_t>(appended.constData()));
            waitForSync();
            CHECK(secondEdit->content().contains(QByteArray("shared-edit")));

            // 保存一次即落盘：两个视图看到的是同一份内容。
            firstEdit->setFocus();
            QString saveError;
            CHECK(workbench->invokeCommand(QStringLiteral("workbench.action.files.save"), &saveError));
            // 保存经 QSaveFile 异步 commit，Windows 上单次 processEvents 不足以等到落盘：
            // 轮询读到内容再断言，句柄每次读完即关（否则挡住 QSaveFile 的 commit）。
            bool saveVisible = false;
            QElapsedTimer saveTimer;
            saveTimer.start();
            while (saveTimer.elapsed() < 2000 && !saveVisible)
            {
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                QFile sharedFile(textPath);
                if (sharedFile.open(QIODevice::ReadOnly | QIODevice::Text))
                    saveVisible = QString::fromUtf8(sharedFile.readAll()).contains(QStringLiteral("shared-edit"));
                sharedFile.close();
            }
            CHECK(saveVisible);

            // 选区保留：另一视图先选中前 5 个字符，编辑本视图后选区仍在。
            secondEdit->send(SCI_SETSELECTIONSTART, 0);
            secondEdit->send(SCI_SETSELECTIONEND, 5);
            const QByteArray marker("typing-marker\n");
            firstEdit->send(SCI_INSERTTEXT, static_cast<uptr_t>(firstEdit->send(SCI_GETLENGTH)),
                            reinterpret_cast<sptr_t>(marker.constData()));
            waitForSync();
            CHECK(secondEdit->content().contains(QByteArray("typing-marker")));
            CHECK(secondEdit->send(SCI_GETSELECTIONSTART) == 0);
            CHECK(secondEdit->send(SCI_GETSELECTIONEND) == 5);

            // 撤销栈还在（对位 TextFileWorkingCopy 的局部替换语义）：另一视图能 undo 掉这次
            // 同步来的改动，结果再同步回本视图——证明同步不是 SETTEXT 式清空历史。
            CHECK(secondEdit->send(SCI_CANUNDO) != 0);
            secondEdit->send(SCI_UNDO);
            CHECK(!secondEdit->content().contains(QByteArray("typing-marker")));
            waitForSync();
            CHECK(!firstEdit->content().contains(QByteArray("typing-marker")));

            // 关掉组 1 的那个视图：组 1 回收，组 0 的视图仍可编辑，共享模型还在。
            CHECK(part->setActiveGroup(1));
            CHECK(part->closeCurrent());
            CHECK(part->groupCount() == 1);
            CHECK(part->groupIndexOfContent(firstView) == 0);
        }
    }

    // 壳侧多实例契约：同一资源在两组各开一份时输入只建一次、视图各建一次；
    // 关闭后视图销毁，再打开重新建输入（不沿用旧模型）。这里只用桩 provider，不涉及业务画布。
    if (auto *part = workbench->editorPart())
    {
        using namespace nextpilot::plotscope::workbench;
        EditorResolverService *resolver = workbench->editorResolver();
        IExtensionContributions stubDoc;
        stubDoc.owner = QStringLiteral("test.shared.editor");
        IWebviewEditor stub;
        stub.viewType = QStringLiteral("test.shared.editor.stub");
        stub.displayName = QStringLiteral("多实例桩");
        stub.priority = QStringLiteral("default");
        stub.selector << ContributedEditorSelector{QStringLiteral("application/x-test-stub"), QString()};
        stubDoc.customEditors << stub;
        CHECK(resolver->validate(stubDoc, stubDoc.owner));
        resolver->declare(stubDoc, stubDoc.owner);
        // 测试进程内不回收：视图回调借用 provider，提前析构会悬空。
        auto *stubProvider = new SharedStubProvider;
        CHECK(resolver->registerEditor(stub.viewType, stubProvider, stubDoc.owner) != nullptr);

        const IResourceEditorInput stubRef{QStringLiteral("test://shared-doc"),
                                           QStringLiteral("application/x-test-stub"), QStringLiteral("共享文档")};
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
        EditorResolverService *resolver = workbench->editorResolver();
        IExtensionContributions doc;
        doc.owner = QStringLiteral("test.second.editor");
        IWebviewEditor second;
        second.viewType = QStringLiteral("test.second.editor.text");
        second.displayName = QStringLiteral("第二文本");
        second.priority = QStringLiteral("default");
        second.selector << ContributedEditorSelector{QStringLiteral("text/plain"), QString()};
        doc.customEditors << second;
        CHECK(resolver->validate(doc, doc.owner));
        resolver->declare(doc, doc.owner);
        // 测试进程内不回收：视图的回调借用 provider，提前析构会造成悬空。
        auto *secondProvider =
            new nextpilot::plotscope::workbench::files::TextFileEditor(nullptr, nullptr, nullptr, nullptr, nullptr);
        CHECK(resolver->registerEditor(second.viewType, secondProvider, doc.owner) != nullptr);

        const IResourceEditorInput shared{textPath, QStringLiteral("text/plain"), QStringLiteral("hello.txt")};
        CHECK(part->setActiveGroup(0));
        QWidget *first = workbench->editorService()->openEditor(QStringLiteral("default"), shared);
        CHECK(first != nullptr);
        CHECK(part->splitGroup());
        QWidget *secondView = workbench->editorService()->openEditor(second.viewType, shared);
        CHECK(secondView != nullptr);
        CHECK(secondView != first);

        auto *firstEdit = dynamic_cast<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>(first);
        auto *secondEdit = dynamic_cast<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>(secondView);
        CHECK(firstEdit != nullptr && secondEdit != nullptr);
        if (firstEdit && secondEdit)
        {
            const QByteArray onlyFirst("only in first\n");
            firstEdit->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(onlyFirst.constData()));
            waitForSync();
            // 两家 provider 各自的模型：不跨 provider 同步。
            CHECK(!secondEdit->content().contains(QByteArray("only in first")));
        }
    }
}

// 文件树缩进参考线契约（1:1 对位 VSCode abstractTree.ts TreeRenderer::_renderIndentGuides，
// renderIndentGuides 默认 onHover）。纯几何裁决，不依赖真渲染；颜色/显隐语义在 ExplorerTreeView。
TEST_CASE("explorer indentGuides onHover contract")
{
    using nextpilot::plotscope::workbench::files::explorerGuideOwner;
    using nextpilot::plotscope::workbench::files::explorerViewDepth;

    // 层级口径守卫：与 QTreeView branch 几何同口径（rootIndex 的直接子节点为 0）。
    // 回归背景：曾按 isValid() 数到模型根，被 setRootIndex 隐藏的根也 valid，
    // 可见层级整体多算一层，导引线相对 twistie 错位一列（穿透展开箭头）。
    QStandardItemModel model;
    // 用真实根 item（index 有效）模拟 setRootIndex 隐藏根的形态；
    // invisibleRootItem() 的 index 是无效的，构造不出该场景。
    auto *hiddenRoot = new QStandardItem("hidden-root");
    model.appendRow(hiddenRoot);
    auto *top = new QStandardItem("top");
    hiddenRoot->appendRow(top);
    auto *child = new QStandardItem("child");
    top->appendRow(child);
    const QModelIndex rootIdx = hiddenRoot->index();
    const QModelIndex topIdx = top->index();
    const QModelIndex childIdx = child->index();
    CHECK(explorerViewDepth(topIdx, rootIdx) == 0);       // 可见第一层 = 0
    CHECK(explorerViewDepth(childIdx, rootIdx) == 1);     // 可见第二层 = 1
    CHECK(explorerViewDepth(topIdx, QModelIndex()) == 1); // 无 rootIndex 时按模型根数
    CHECK(explorerViewDepth(childIdx, QModelIndex()) == 2);
    CHECK(explorerViewDepth(QModelIndex(), rootIdx) == 0); // 无效 index 安全

    // guide 归属节点：行在可见深度 level 的祖先（基准 _renderIndentGuides 沿 parent 链收集）。
    // 行 depth d 画 level 0..d-1 共 d 条 guide；child 行（depth 1）只画 level 0，归属 top。
    CHECK(explorerGuideOwner(childIdx, 0, rootIdx) == topIdx);
    // level ∈ [0, depth)：越界（含 child 行的 level 1）无 guide，返回无效 index。
    CHECK(!explorerGuideOwner(topIdx, 0, rootIdx).isValid());
    CHECK(!explorerGuideOwner(childIdx, 1, rootIdx).isValid());
    CHECK(!explorerGuideOwner(childIdx, -1, rootIdx).isValid());
}

// offscreen 渲染悬停前后视口截图，供像素级人工核对。
// 仅当设置 PS_EXPLORER_GUIDE_SHOT_DIR 时渲染出图，CI 不跑、断言只守契约不锁像素。
TEST_CASE("explorer indentGuides hover screenshots")
{
    const char *shotDirEnv = std::getenv("PS_EXPLORER_GUIDE_SHOT_DIR");
    if (shotDirEnv == nullptr)
        return;
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);
    const QString shotDir = QString::fromLocal8Bit(shotDirEnv);
    QDir().mkpath(shotDir);

    // 三层结构：ws/A/{a.txt, B/{b.txt}}, ws/C/{c.txt}, ws/F.txt
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString ws = dir.path();
    CHECK(QDir().mkpath(ws + QStringLiteral("/A/B")));
    CHECK(QDir().mkpath(ws + QStringLiteral("/C")));
    writeFile(ws + QStringLiteral("/F.txt"), "f\n");
    writeFile(ws + QStringLiteral("/A/a.txt"), "a\n");
    writeFile(ws + QStringLiteral("/A/B/b.txt"), "b\n");
    writeFile(ws + QStringLiteral("/C/c.txt"), "c\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-guide-shot");
    spec.displayName = QStringLiteral("Explorer indentGuides screenshots");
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

    // QFileSystemModel 懒加载：多轮 expandAll + 事件循环，直到三层都可见。
    const QModelIndex root = tree->rootIndex();
    for (int round = 0; round < 6; ++round)
    {
        tree->expandAll();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 60);
        for (QModelIndex p = root; p.isValid();)
        {
            while (viewModel->canFetchMore(p))
                viewModel->fetchMore(p);
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            QModelIndex next;
            for (int r = 0; r < viewModel->rowCount(p) && !next.isValid(); ++r)
            {
                QModelIndex c = viewModel->index(r, 0, p);
                while (viewModel->canFetchMore(c))
                    viewModel->fetchMore(c);
                if (viewModel->hasChildren(c))
                    next = c;
            }
            p = next;
        }
    }
    tree->resize(320, 480);
    tree->show();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

    auto shot = [&](const char *name) {
        const QImage img = tree->viewport()->grab().toImage();
        CHECK(img.save(shotDir + QStringLiteral("/") + name));
    };

    const auto findRow = [&](const QModelIndex &parent, const QString &name) -> QModelIndex {
        for (int r = 0; r < viewModel->rowCount(parent); ++r)
        {
            const QModelIndex c = viewModel->index(r, 0, parent);
            if (viewModel->data(c, Qt::DisplayRole).toString().compare(name, Qt::CaseInsensitive) == 0)
                return c;
        }
        return {};
    };
    const QModelIndex aIdx = findRow(root, QStringLiteral("A"));
    const QModelIndex bIdx = findRow(aIdx, QStringLiteral("B"));
    REQUIRE(aIdx.isValid());
    REQUIRE(bIdx.isValid());

    // a) 不悬停：全树无线（基准 CSS .monaco-list:hover 才 opacity:1）。
    shot("0-no-hover.png");

    // b) 进入悬停（基准 :hover 是整树开关，与悬停行无关）：全部 guide 可见。
    // 选中已展开文件夹 B 作为 active 种子（基准 _onDidChangeActiveNodes：
    // focus/选中已展开有子节点 → 自身进 active 集，其列用高亮色）。
    tree->setCurrentIndex(bIdx);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
    QEvent enterEv(QEvent::Enter);
    QApplication::sendEvent(tree->viewport(), &enterEv);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 60);
    shot("1-hover-all-guides.png");

    // c) 离开：全树无线。
    QEvent leaveEv(QEvent::Leave);
    QApplication::sendEvent(tree->viewport(), &leaveEv);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 60);
    shot("2-leave.png");

    // 几何事实落盘，便于对照截图读数。
    QFile geo(shotDir + QStringLiteral("/geometry.txt"));
    CHECK(geo.open(QIODevice::WriteOnly | QIODevice::Text));
    geo.write(qPrintable(QStringLiteral("indent=%1\n").arg(tree->indentation())));
    geo.close();
}
