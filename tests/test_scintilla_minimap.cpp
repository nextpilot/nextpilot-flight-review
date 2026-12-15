// Scintilla minimap：对位 VSCode `editor.minimap.size` 三档语义的回归。
//
// 断言只走用户可见行为（点击 minimap 后落到哪一行），不读实现内部字段：
// 同一 y 下，压缩越狠（每行像素越少）命中的行号越大；fit 与 proportional 在
// "内容放得下"时同为不放大，fill 则会放大（同一 y 命中更小的行号）。
// 基准出处：`vs/editor/common/config/editorOptions.ts` 的 `_computeMinimapLayout`
// （size 三档）与 `computeContainedMinimapLineCount`（fill/fit 的 desiredRatio），
// `vs/editor/browser/viewParts/minimap/minimap.ts` 的点击命中（命中行居中 reveal）。

#include "workbench/contrib/files/browser/editors/textFileEditor.h"
#include "ScintillaEditorWidget.h"
#include "ScintillaMinimap.h"

#include "Scintilla.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QWidget>

#include "doctest_compat.h"

using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;
using nextpilot::plotscope::scintillaeditor::ScintillaMinimap;

namespace {

// QApplication 只建一次（同 test_scintilla_editor 的生命周期说明：不析构，避开 exit 时的析构顺序）。
QApplication &qapp()
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "ps_test_scintilla_minimap";
    static char *argv[] = {arg0, nullptr};
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

// 建一份 lineCount 行的临时文件，返回路径；调用方负责生命周期（QTemporaryDir 在用例内）。
QString writeLines(const QTemporaryDir &dir, int lineCount)
{
    const QString path = dir.filePath(QStringLiteral("minimap.txt"));
    QByteArray content;
    for (int i = 0; i < lineCount; ++i)
        content += QByteArray("line ") + QByteArray::number(i) + '\n';
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write(content);
    file.close();
    return path;
}

// 读回刚写的正文：ScintillaEditorWidget 自身不读盘，正文由 provider 装载，测试里显式注入。
QByteArray fileContent(const QString &path)
{
    QFile file(path);
    REQUIRE(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

// 在 minimap 上按下一次，返回编辑器据此次点击落到哪一行（1 基）。
int clickLine(ScintillaEditorWidget &editor, ScintillaMinimap &minimap, int y)
{
    QMouseEvent press(QEvent::MouseButtonPress, QPointF(4, y), minimap.mapToGlobal(QPoint(4, y)), Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&minimap, &press);
    QCoreApplication::processEvents();
    // SCI_GETFIRSTVISIBLELINE 是 0 基首行；点击把命中行放到视口中部，故只比较相对大小与夹取后的边界。
    return static_cast<int>(editor.send(SCI_GETFIRSTVISIBLELINE));
}

} // namespace

TEST_CASE("minimap size 三档：proportional / fill / fit")
{
    qapp();
    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    SUBCASE("文档放得下：fill 放大，fit 与 proportional 不放大")
    {
        const QString path = writeLines(dir, 20);
        nextpilot::plotscope::workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"),
                                                                  QStringLiteral("minimap.txt")};
        ScintillaEditorWidget editor(nullptr, ref);
        editor.resize(400, 100);
        editor.show();
        editor.applyModelText(fileContent(path));

        ScintillaMinimap minimap(&editor);
        minimap.resize(80, 100);
        minimap.show();

        const int y = 50;
        minimap.setSize(ScintillaMinimap::Size::Proportional);
        const int proportional = clickLine(editor, minimap, y);
        minimap.setSize(ScintillaMinimap::Size::Fit);
        const int fit = clickLine(editor, minimap, y);
        minimap.setSize(ScintillaMinimap::Size::Fill);
        const int fill = clickLine(editor, minimap, y);

        // proportional 与 fit：每行仍是基础行高（2px），同一 y 命中同一行。
        CHECK(proportional == fit);
        // fill 放大到 2 倍基础行高（基准 maxMinimapScale = scale + 1），同一 y 只命中一半行数。
        CHECK(fill < proportional);
        // 上限是 2 倍而不是任意倍数：20 行想放大 2.5 倍，被钳到 2 倍后同一 y 仍落在文档中段；
        // 若按 5 倍放大，同一 y 会落到第 5 行以内（更小）。
        CHECK(fill >= 3);
    }

    SUBCASE("文档放不下：fill 与 fit 都压缩，proportional 保持基础行高")
    {
        const QString path = writeLines(dir, 200);
        nextpilot::plotscope::workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"),
                                                                  QStringLiteral("minimap.txt")};
        ScintillaEditorWidget editor(nullptr, ref);
        editor.resize(400, 100);
        editor.show();
        editor.applyModelText(fileContent(path));

        ScintillaMinimap minimap(&editor);
        minimap.resize(80, 100);
        minimap.show();

        const int y = 50;
        minimap.setSize(ScintillaMinimap::Size::Proportional);
        const int proportional = clickLine(editor, minimap, y);
        minimap.setSize(ScintillaMinimap::Size::Fit);
        const int fit = clickLine(editor, minimap, y);
        minimap.setSize(ScintillaMinimap::Size::Fill);
        const int fill = clickLine(editor, minimap, y);

        // 200 行 × 2px = 400px 压进 100px → 每行 1px，同一 y 命中行数约为 proportional 的 4 倍。
        CHECK(fill > proportional);
        CHECK(fit == fill);
    }

    SUBCASE("proportional 从文档第一行开始，不随视口平移")
    {
        const QString path = writeLines(dir, 200);
        nextpilot::plotscope::workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"),
                                                                  QStringLiteral("minimap.txt")};
        ScintillaEditorWidget editor(nullptr, ref);
        editor.resize(400, 100);
        editor.show();
        editor.applyModelText(fileContent(path));

        ScintillaMinimap minimap(&editor);
        minimap.resize(80, 100);
        minimap.show();
        minimap.setSize(ScintillaMinimap::Size::Proportional);

        // 先把编辑器滚到文末，再点 minimap 顶部：命中仍是文档顶部附近——
        // 基准 proportional 的 minimap 内容不平移（minimapHeightIsEditorHeight 分支 startLineNumber=1）。
        editor.send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(150));
        const int top = clickLine(editor, minimap, 1);
        CHECK(top <= 1);
    }
}
