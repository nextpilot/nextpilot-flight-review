// A9h：多视图两条遗留验收的可判定证据（doctest）。
// 一个 TU = 一个可执行文件，用例由 ps_doctest_discover_tests 注册成 case 级 CTest。
// 不引入产品侧钩子：同步次数用接收视图文档的 contentsChange 信号数观测——
// 一次 flush 只替换一次内容，多次 flush 就是多次信号。

#include "doctest/doctest.h"

#include "EditorService.h"
#include "Layout.h"
#include "TextEditorProvider.h"
#include "TextFileEditor.h"
#include "workbench/common/views/ViewRegistry.h"
#include "parts/editor/EditorPart.h"

#include <DockManager.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QLabel>
#include <QMainWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTextDocument>

namespace {

// QApplication 只建一次：doctest 的 main 在 ps_test_main 里，不带 Qt 事件循环。
QApplication &qapp()
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "ps_test_editor_multiview";
    static char *argv[] = {arg0, nullptr};
    static QApplication instance(argc, argv);
    return instance;
}

// 把事件循环推到定时器到点：防抖 150ms，留足余量。
void spin(int timeoutMs = 400)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

// 只实现 createEditor（不实现 createInput）= 不支持共享；计数用来看有没有造第二份。
class NoInputProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &, QWidget *parent) override
    {
        ++createCalls;
        return new QLabel(QStringLiteral("no-input view"), parent);
    }
    int createCalls = 0;
};

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write(content);
    file.close();
}

} // namespace

TEST_CASE("防抖窗口内连续编辑只同步一次")
{
    qapp();
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("multi.txt"));
    writeFile(path, QByteArray("line1\n"));

    // 声明顺序是必要条件：视图回调借用 provider，host 析构会连带视图销毁；
    // 逆序析构保证 host（及其子视图）先于 provider 消失，重排会让回调打到已释放的 provider。
    nextpilot::plotscope::workbench::files::TextEditorProvider provider;
    QWidget host;
    const nextpilot::plotscope::workbench::ResourceRef ref{path, QStringLiteral("text/plain"),
                                                           QStringLiteral("multi.txt")};
    auto input = provider.createInput(ref);
    REQUIRE(input != nullptr);
    QWidget *viewA = provider.createView(input, ref, &host);
    QWidget *viewB = provider.createView(input, ref, &host);
    REQUIRE(viewA != nullptr);
    REQUIRE(viewB != nullptr);
    REQUIRE(viewA != viewB);

    auto *editA = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(viewA);
    auto *editB = dynamic_cast<nextpilot::plotscope::workbench::files::TextFileEditor *>(viewB);
    REQUIRE(editA != nullptr);
    REQUIRE(editB != nullptr);

    // 数接收视图的文档变更：一次同步只该产生一次（局部替换一次），多次同步就是多次。
    QSignalSpy changes(editB->document(), &QTextDocument::contentsChange);
    REQUIRE(changes.isValid());

    // 同一个 150ms 窗口内敲三次：后两次只是把定时器重启，不该各自同步一次。
    editA->moveCursor(QTextCursor::End);
    editA->insertPlainText(QStringLiteral("a"));
    editA->insertPlainText(QStringLiteral("b"));
    editA->insertPlainText(QStringLiteral("c"));
    // 防抖窗口内另一视图不该已经被同步。
    CHECK(changes.count() == 0);
    // 事件驱动等第一次同步落定，再留一段静默期确认没有第二次：
    // 静默期 500ms 远大于 150ms 防抖；若产品把防抖调大，这里要同步调大。
    REQUIRE(changes.wait(1000));
    CHECK(changes.count() == 1);
    spin(500);
    CHECK(changes.count() == 1);

    CHECK(editB->toPlainText().contains(QStringLiteral("line1\nabc")));
}

TEST_CASE("无 createInput 的 provider 在第二组再打开不造副本")
{
    qapp();

    // 只装配壳的中央区三件（Layout / EditorPart / EditorService），不启完整 Workbench。
    QMainWindow window;
    // part 先声明、layout 后声明：Layout 借用 EditorPart 指针，析构顺序保证 layout 先走，
    // part 仍存活，不会出现 Layout 收尾时读到已销毁的 EditorPart。
    nextpilot::plotscope::workbench::EditorPart part;
    nextpilot::plotscope::workbench::Layout layout;
    layout.ensureDock(&window, &part);
    part.install();

    nextpilot::plotscope::workbench::ViewRegistry registry;
    nextpilot::plotscope::workbench::ContributesDoc doc;
    doc.owner = QStringLiteral("test.noinput");
    nextpilot::plotscope::workbench::ContributedCustomEditor editor;
    editor.viewType = QStringLiteral("test.noinput.editor");
    editor.displayName = QStringLiteral("无输入桩");
    editor.priority = 97;
    editor.selector << nextpilot::plotscope::workbench::ContributedEditorSelector{
        QStringLiteral("application/x-noinput"), QString()};
    doc.customEditors << editor;
    REQUIRE(registry.declare(doc, doc.owner));

    // 测试进程内不回收：视图回调借用 provider，提前析构会悬空。
    auto *provider = new NoInputProvider;
    REQUIRE(registry.registerEditorProvider(editor.viewType, provider, doc.owner) != nullptr);

    nextpilot::plotscope::workbench::EditorService service(registry, &layout, &part, &window);
    const nextpilot::plotscope::workbench::ResourceRef ref{
        QStringLiteral("test://no-input"), QStringLiteral("application/x-noinput"), QStringLiteral("无输入")};

    REQUIRE(part.setActiveGroup(0));
    QWidget *first = service.openEditor(editor.viewType, ref);
    REQUIRE(first != nullptr);
    CHECK(provider->createCalls == 1);

    // 第二组再打开同一资源：不支持共享就聚焦已有页签，不再造一份。
    REQUIRE(part.splitGroup());
    QWidget *second = service.openEditor(editor.viewType, ref);
    CHECK(second == first);
    CHECK(provider->createCalls == 1);
    CHECK(part.groupCount() == 2);
}
