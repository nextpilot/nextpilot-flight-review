// A0-M6c 回归：中央区第二页签（脚本编辑器）里的内层页签必须被识别为多页签。
// 旧实现只看 EditorPart::content()（首个中央内容画布）的祖先链，脚本页签恒被判 false。

#include "parts/editor/EditorPart.h"

#include <DockManager.h>

#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <QWidget>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *what)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    QMainWindow window;
    ads::CDockManager dock(&window);
    nextpilot::plotscope::workbench::EditorPart part;
    part.attach(&dock);
    part.install();

    // 先开画布：它成为首个中央内容（content() 记住的就是它）。
    auto *canvas = new QWidget;
    check(part.setContent(canvas, QStringLiteral("画布"), QIcon()) != nullptr, "canvas dock");

    // 再开脚本编辑器：兄弟页签，内层有两个脚本页签。
    auto *scriptHost = new QWidget;
    auto *scriptTabs = new QTabWidget(scriptHost);
    auto *tabOne = new QWidget;
    auto *tabTwo = new QWidget;
    scriptTabs->addTab(tabOne, QStringLiteral("脚本 1"));
    scriptTabs->addTab(tabTwo, QStringLiteral("脚本 2"));
    check(part.setContent(scriptHost, QStringLiteral("脚本编辑器"), QIcon()) != nullptr, "script dock");

    // 焦点在第二个中央页签（脚本编辑器）的内层页签里。
    check(part.isMultiTabAtFocus(scriptTabs->widget(0)), "focus in script multi-tab");
    // 焦点在首个内容画布时不算多页签。
    check(!part.isMultiTabAtFocus(canvas), "focus in canvas is not multi-tab");
    // 组内页签一律可关闭，关掉即销毁；首组关空后补占位页签，组本身不回收。
    check(part.activateIndex(1) && part.hasClosableTab(), "script tab closable");
    check(part.activateIndex(0) && part.hasClosableTab(), "canvas tab closable");
    check(part.closeCurrent(), "close canvas tab");
    check(part.groupCount() == 1 && part.widgets().size() == 1 && part.widgets().first() == scriptHost,
          "closing canvas leaves the other tab");
    check(part.activateIndex(0) && part.closeCurrent(), "close the last tab of the first group");
    check(part.groupCount() == 1 && part.widgets().isEmpty(), "first group re-arms a placeholder");
    auto *reopened = new QWidget; // 旧画布控件关闭后已 deleteLater，不能复用
    check(part.setContent(reopened, QStringLiteral("画布"), QIcon()) != nullptr, "reopen canvas after placeholder");
    check(part.widgets().size() == 1 && part.widgets().first() == reopened, "reopened canvas is the only tab");

    // 中央区多组：分裂出右侧新组，新组有自己的页签；组内唯一页签关闭后回收。
    check(part.splitGroup(), "split right group");
    check(part.groupCount() == 2, "two editor groups");
    auto *compare = new QWidget;
    check(part.setContent(compare, QStringLiteral("对比"), QIcon()) != nullptr, "content into split group");
    check(part.widgets().size() == 1 && part.widgets().first() == compare, "split group has its own tab");
    check(part.hasClosableTab(), "split group tab closable");
    check(part.setActiveGroup(0), "back to first group");
    check(part.widgets().size() == 1 && part.widgets().first() == reopened, "first group keeps its tab");
    check(part.setActiveGroup(1) && part.closeCurrent(), "close split group tab");
    check(part.groupCount() == 1, "empty group recycled");

    // 分出来又不开内容：占位页签可关闭，关掉它就把空组回收。
    check(part.splitGroup() && part.groupCount() == 2, "split empty group");
    check(part.closeCurrent(), "close empty group placeholder");
    check(part.groupCount() == 1, "empty group recycled on close");

    // 打开落点跟随激活组：回到组 0 后不带组下标打开，内容应落在组 0。
    check(part.setActiveGroup(0), "active group back to 0");
    auto *later = new QWidget;
    check(part.setContent(later, QStringLiteral("后开"), QIcon()) != nullptr, "content lands in active group");
    check(part.widgets().size() == 2 && part.widgets().last() == later, "default placement follows active group");

    // 跨组聚焦：内容在组 0、激活组在组 1 时，activateGroupOf 要把组 0 拉回激活。
    check(part.splitGroup() && part.groupCount() == 2, "split again");
    check(part.activeGroupIndex() == 1, "split group becomes active");
    check(part.activateGroupOf(reopened), "activate the group holding the canvas");
    check(part.activeGroupIndex() == 0, "canvas group is active again");
    check(part.currentTitle() == QStringLiteral("画布"), "canvas tab raised");

    if (g_failures == 0)
        std::fprintf(stdout, "editor_part: ALL PASS\n");
    return g_failures == 0 ? 0 : 1;
}
