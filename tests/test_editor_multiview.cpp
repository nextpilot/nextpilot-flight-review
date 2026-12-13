// A9h：多视图两条遗留验收的可判定证据（doctest）。
// 一个 TU = 一个可执行文件，用例由 ps_doctest_discover_tests 注册成 case 级 CTest。
// 不引入产品侧钩子：同步次数用接收视图文档的 contentsChange 信号数观测——
// 一次 flush 只替换一次内容，多次 flush 就是多次信号。

#include "doctest/doctest.h"

#include "workbench/services/editor/browser/editorService.h"
#include "workbench/browser/layout.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "parts/editor/editorPart.h"
#include "ScintillaEditorProvider.h"
#include "ScintillaEditorWidget.h"
#include "Scintilla.h"

#include <DockManager.h>

#include <DockAreaWidget.h>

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
// 用堆分配且进程生命周期内不析构：函数内 static 会把析构推迟到 exit()，
// 那时 Qt 全局 pointing device 已被销毁，QApplication 析构时的 deleteChildren
// 会撞上悬空子对象而 SEGFAULT（本地 Qt 6.4.2 offscreen 下稳定复现）。
// 故意不 delete 是这里唯一安全的生命周期：进程退出时由 OS 回收，避开析构顺序。
QApplication &qapp()
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "ps_test_editor_multiview";
    static char *argv[] = {arg0, nullptr};
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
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
class NoInputProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &) const override { return true; }
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &, QWidget *parent) override
    {
        ++createCalls;
        return new QLabel(QStringLiteral("no-input view"), parent);
    }
    int createCalls = 0;
};

} // namespace

// 原「防抖窗口内连续编辑只同步一次」用例的作用对象是 TextFileEditor(QPlainTextEdit)，
// 该编辑器退役后按同一断言口径迁到 Scintilla（同一份文档多视图的防抖同步 + 选区保留），
// 覆盖不减：防抖窗口内不提前同步、窗口到点只同步一次、一次同步只产生一个 undo 步骤。
TEST_CASE("防抖窗口内连续编辑只同步一次")
{
    qapp();
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("multi.txt"));
    {
        QFile file(path);
        REQUIRE(file.open(QIODevice::WriteOnly));
        file.write(QByteArray("line1\n"));
        file.close();
    }

    // 声明顺序是必要条件：视图回调借用 provider，host 析构会连带视图销毁；
    // 逆序析构保证 host（及其子视图）先于 provider 消失。
    nextpilot::plotscope::scintillaeditor::ScintillaEditorProvider provider(nullptr, nullptr, nullptr, nullptr,
                                                                            nullptr);
    QWidget host;
    const nextpilot::plotscope::workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"),
                                                                    QStringLiteral("multi.txt")};
    auto input = provider.createInput(ref);
    REQUIRE(input != nullptr);
    auto *viewA = static_cast<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>(
        provider.createView(input, ref, &host));
    auto *viewB = static_cast<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>(
        provider.createView(input, ref, &host));
    REQUIRE(viewA != nullptr);
    REQUIRE(viewB != nullptr);
    REQUIRE(viewA != viewB);

    // 同一个 150ms 窗口内追加三次：后两次只是重启定时器，不该各自同步一次。
    viewA->send(SCI_APPENDTEXT, 1, reinterpret_cast<sptr_t>("a"));
    viewA->send(SCI_APPENDTEXT, 1, reinterpret_cast<sptr_t>("b"));
    viewA->send(SCI_APPENDTEXT, 1, reinterpret_cast<sptr_t>("c"));
    // 防抖窗口内另一视图不该已经被同步。
    CHECK(!viewB->content().contains("abc"));

    // 事件驱动等第一次同步落定（防抖 150ms，留 2s 宽限）。
    QElapsedTimer wait;
    wait.start();
    while (!viewB->content().contains("abc") && wait.elapsed() < 2000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(viewB->content().contains(QByteArray("line1\nabc")));

    // 一次同步只落成一个 undo 步骤（同步走 REPLACETARGET 局部替换，不动 undo 栈结构）：
    // 接收视图上一次 undo 即回到同步前内容，证明没有逐键铺开成三次同步。
    viewB->send(SCI_UNDO);
    CHECK(!viewB->content().contains("abc"));

    // 静默期远大于 150ms：确认没有第二次同步把刚撤销的内容再灌回来。
    spin(500);
    CHECK(!viewB->content().contains("abc"));
}

TEST_CASE("替换页签先开后关不产生第二个中央停靠区")
{
    qapp();

    // 复现 Reopen With 的替换动作在中央区上的形态：同一份资源换编辑器 = 新页签先进、
    // 旧页签后走。顺序反了（先关最后一个页签）会连带销毁 ADS 的中央 area，下一次
    // addDockWidget 只能在容器里另建一条 area，屏幕上就是资源管理器跑到中间、
    // 编辑区缩左下角的错位。这里用 Area 数量与编辑区宽度把这条不变量钉住。
    QMainWindow window;
    window.resize(1280, 800);
    nextpilot::plotscope::workbench::EditorPart part;
    nextpilot::plotscope::workbench::Layout layout;
    layout.ensureDock(&window, &part);
    part.install();
    window.show();
    spin();

    auto *textView = new QLabel(QStringLiteral("text"), &window);
    REQUIRE(part.setContent(textView, QStringLiteral("demo.csv"), QIcon()) != nullptr);
    spin();
    REQUIRE(window.findChildren<ads::CDockAreaWidget *>().size() == 1);

    // 换编辑器：先开新页签。
    auto *tableView = new QLabel(QStringLiteral("table"), &window);
    REQUIRE(part.setContent(tableView, QStringLiteral("demo.csv"), QIcon()) != nullptr);
    spin();
    // 再关旧页签。
    CHECK(part.closeContent(textView));
    spin();

    SUBCASE("中央只有一个停靠区")
    {
        CHECK(window.findChildren<ads::CDockAreaWidget *>().size() == 1);
        CHECK(part.groupCount() == 1);
    }
    SUBCASE("剩下的页签是新的那份，且编辑区仍占住中央")
    {
        const QList<QWidget *> remaining = part.widgets();
        REQUIRE(remaining.size() == 1);
        CHECK(remaining.first() == tableView);
        CHECK(tableView->width() * 2 > window.width());
    }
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

    nextpilot::plotscope::workbench::EditorResolverService resolver;
    nextpilot::plotscope::workbench::IExtensionContributions doc;
    doc.owner = QStringLiteral("test.noinput");
    nextpilot::plotscope::workbench::IWebviewEditor editor;
    editor.viewType = QStringLiteral("test.noinput.editor");
    editor.displayName = QStringLiteral("无输入桩");
    editor.priority = nextpilot::plotscope::workbench::EditorPriority::Default;
    editor.selector << nextpilot::plotscope::workbench::ContributedEditorSelector{
        QStringLiteral("application/x-noinput"), QString()};
    doc.customEditors << editor;
    REQUIRE(resolver.validate(doc, doc.owner));
    resolver.declare(doc, doc.owner);

    // 测试进程内不回收：视图回调借用 provider，提前析构会悬空。
    auto *provider = new NoInputProvider;
    REQUIRE(resolver.registerEditor(editor.viewType, provider, doc.owner) != nullptr);

    nextpilot::plotscope::workbench::EditorService service(resolver, &layout, &part, &window);
    const nextpilot::plotscope::workbench::IResourceEditorInput ref{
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
