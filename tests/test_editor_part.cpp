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
    // 首个内容不可关闭，脚本页签可关闭。
    check(part.activateIndex(1) && part.hasClosableTab(), "script tab closable");
    check(part.activateIndex(0) && !part.hasClosableTab(), "canvas tab not closable");

    if (g_failures == 0)
        std::fprintf(stdout, "editor_part: ALL PASS\n");
    return g_failures == 0 ? 0 : 1;
}
