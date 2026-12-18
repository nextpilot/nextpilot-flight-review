// ZoneWidget 浮层基座：show/hide/relayout/annotation 让位/sash 边界，逐条对位基准
// zoneWidget.ts 的方法面语义（1.148.0 src/vs/editor/contrib/zoneWidget/browser/zoneWidget.ts）。
// 载体差异见 zoneWidget.h 头注；此处断言均按基准逻辑 + Scintilla 承载手推。

#include "editor/contrib/zoneWidget/browser/zoneWidget.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h" // tests 豁免域：白盒断言直接用 SCI_*/sptr_t（承载头 pimpl 后不再传递）

#include "editor/common/services/languageService.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <memory>
#include <cmath>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;

// 与 test_scintilla_editor 同款最小语言服务：lua 一个语言 id 即够（zone 让位与 lexer 无关，
// 仅需 widget 构造路径可用）。
namespace {
workbench::LanguageService *scintillaLanguages()
{
    static workbench::LanguageService *languages = [] {
        auto *service = new workbench::LanguageService();
        workbench::ILanguageContribution lua;
        lua.id = QStringLiteral("lua");
        lua.extensions = {QStringLiteral(".lua")};
        service->registerLanguage(lua);
        return service;
    }();
    return languages;
}
} // namespace

namespace {

// 对位基准派生 ZoneWidget 的用法（peekView/gotoError 均派生 _fillContainer/_doLayout）。
class TestZoneWidget final : public editor::ZoneWidget
{
public:
    using editor::ZoneWidget::ZoneWidget;

    int fillCalls = 0;
    int layoutCalls = 0;
    int lastLayoutHeight = -1;
    int lastLayoutWidth = -1;

    // 基准 _relayout/_getResizeBounds 是 protected——测试经派生类公开转发调用。
    void relayoutPublic(int lines, bool useMax = false) { relayout(lines, useMax); }
    QPair<int, int> boundsPublic() const { return resizeBounds(); }

protected:
    void fillContainer(QFrame *container) override
    {
        Q_UNUSED(container);
        ++fillCalls;
    }
    void doLayout(int heightInPixel, int widthInPixel) override
    {
        ++layoutCalls;
        lastLayoutHeight = heightInPixel;
        lastLayoutWidth = widthInPixel;
    }
};

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("zone.lua")};
}

QApplication *zoneTestApp()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication app(_argc, _argv); // 首次调用初始化，后续复用（doctest case 顺序执行）
    return &app;
}
} // namespace

TEST_CASE("editor zoneWidget: show 让位与几何（对位 _showImpl）")
{
    (void)zoneTestApp();
    QTemporaryDir dir;
    const auto ref = makeRef(dir, "zone.lua", "local a = 1\nlocal b = 2\nlocal c = 3\nlocal d = 4\n");
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(600, 400);
    editor.show();
    QApplication::processEvents();

    TestZoneWidget w(&editor);
    w.create();
    CHECK(w.fillCalls == 1); // create → _fillContainer 恰一次

    // 默认 options（对位 defaultOptions）：showArrow/showFrame = true
    const int lineHeight = static_cast<int>(editor.send(SCI_TEXTHEIGHT, 0));
    CHECK(lineHeight > 0);

    // show(Range(2,1,2,1), 5)：锚行 2 后让位 5 行（viewport 400px / lineHeight ≈ 17 → maxHeight
    // = max(12, 400/17*0.8) = 12+，clamp 不触发 → heightInLines 保持 5）。
    w.show(editor::core::Range(2, 1, 2, 1), 5);
    QApplication::processEvents();

    // annotation 让位：锚行 2（0 基 1）的 annotation 行数 = 5。
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 1) == 5);
    // position()：_positionMarkerId.getRange(0) → show 落下的 range 起点。
    const auto pos = w.position();
    if (pos.has_value())
    {
        CHECK(pos->lineNumber == 2);
        CHECK(pos->column == 1);
    }
    else
    {
        CHECK_MESSAGE(false, "position() 应有值");
    }
    // doLayout 高度 = heightInLines*lineHeight - decoratingElementsHeight（arrow 2*(lh/3) + frame 2*(lh/9)）。
    const int decorate =
        2 * static_cast<int>(std::lround(lineHeight / 3.0)) + 2 * static_cast<int>(std::lround(lineHeight / 9.0));
    CHECK(w.lastLayoutHeight == 5 * lineHeight - decorate);
    CHECK(w.layoutCalls >= 1);
    // widget 几何：高度 = heightInLines * lineHeight。
    CHECK(w.height() == 5 * lineHeight);
    // widget 已显示且不可见时也挂在父控件上（overlay 承载）。
    CHECK(w.parentWidget() == &editor);

    // hide（对位 :368）：annotation 清空、_viewZone 释放、position 归零。
    w.hide();
    QApplication::processEvents();
    const int linesAfterHide = static_cast<int>(editor.send(SCI_ANNOTATIONGETLINES, 1));
    CHECK_MESSAGE(linesAfterHide == 0, "after hide, annotation lines=" << linesAfterHide);
    CHECK_FALSE(w.position().has_value());
}

TEST_CASE("editor zoneWidget: heightInLines 视口钳制（对位 _getMaximumHeightInLines）")
{
    QTemporaryDir dir;
    (void)zoneTestApp();
    const auto ref = makeRef(dir, "clamp.lua", QByteArray("local x = 1\n").repeated(60));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(500, 200); // 视口 200px：maxHeight = max(12, 200/lh*0.8)
    editor.show();
    QApplication::processEvents();

    TestZoneWidget w(&editor);
    w.create();
    const int lineHeight = static_cast<int>(editor.send(SCI_TEXTHEIGHT, 0));
    const int expectedMax = std::max(12, static_cast<int>(200 / static_cast<double>(lineHeight) * 0.8));

    w.show(editor::core::Range(3, 1, 3, 1), 50); // 请求 50 行 > 上限 → 钳到 expectedMax
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 2) == expectedMax);
    CHECK(w.height() == expectedMax * lineHeight);
}

TEST_CASE("editor zoneWidget: _relayout 与 sash 边界（对位 _relayout/_getResizeBounds）")
{
    QTemporaryDir dir;
    (void)zoneTestApp();
    const auto ref = makeRef(dir, "relayout.lua", QByteArray("local x = 1\n").repeated(40));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(600, 600);
    editor.show();
    QApplication::processEvents();

    TestZoneWidget w(&editor);
    w.create();
    // resizeBounds 对位 :601：{minLines: 5, maxLines: 35}。
    CHECK(w.boundsPublic() == qMakePair(5, 35));

    w.show(editor::core::Range(1, 1, 1, 1), 10);
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 0) == 10);

    // relayout 到 20：annotation 重落。
    w.relayoutPublic(20);
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 0) == 20);
    CHECK(w.height() == 20 * static_cast<int>(editor.send(SCI_TEXTHEIGHT, 0)));

    // useMax=true：请求超过上限时钳制。
    const int lineHeight = static_cast<int>(editor.send(SCI_TEXTHEIGHT, 0));
    const int expectedMax =
        std::max(12, static_cast<int>(editor.viewport()->height() / static_cast<double>(lineHeight) * 0.8));
    w.relayoutPublic(100, /*useMax=*/true);
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 0) == std::min(100, expectedMax));

    // relayout 同值：no-op（对位 :591 heightInLines !== newHeightInLines 才动）。
    // useMax 后当前实际行数是钳制值（可能 != 20），以现值 relayout 验证 no-op。
    const int current = static_cast<int>(editor.send(SCI_ANNOTATIONGETLINES, 0));
    const int before = w.layoutCalls;
    w.relayoutPublic(current);
    CHECK(w.layoutCalls == before);
}

TEST_CASE("editor zoneWidget: updatePositionAndHeight（对位 :352）")
{
    QTemporaryDir dir;
    (void)zoneTestApp();
    const auto ref = makeRef(dir, "movepos.lua", QByteArray("local x = 1\n").repeated(20));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(500, 500);
    editor.show();
    QApplication::processEvents();

    TestZoneWidget w(&editor);
    w.create();
    w.show(editor::core::Range(1, 1, 1, 1), 6);
    QApplication::processEvents();

    // 移到行 5 + 高度改 8：annotation 落到行 5（0 基 4），旧行 0 清空。
    w.updatePositionAndHeight(editor::core::Position{5, 1}, 8);
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 0) == 0);
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 4) == 8);
    const auto pos = w.position();
    if (pos.has_value())
    {
        CHECK(pos->lineNumber == 5);
    }
    else
    {
        CHECK_MESSAGE(false, "position() 应有值");
    }

    // heightInLines 缺省：保持原高度（对位 :355 heightInLines ?? viewZone.heightInLines）。
    w.updatePositionAndHeight(editor::core::Range(7, 1, 7, 1));
    QApplication::processEvents();
    CHECK(editor.send(SCI_ANNOTATIONGETLINES, 6) == 8);
}

TEST_CASE("editor zoneWidget: style 色值与 Arrow（对位 style/_applyStyles）")
{
    QTemporaryDir dir;
    (void)zoneTestApp();
    const auto ref = makeRef(dir, "style.lua", "local a = 1\nlocal b = 2\n");
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(400, 300);
    editor.show();
    QApplication::processEvents();

    TestZoneWidget w(&editor);
    w.create();
    w.show(editor::core::Range(1, 1, 1, 1), 5);
    QApplication::processEvents();
    CHECK(w.hasFocus() == false); // 未获得焦点

    // style(frameColor/arrowColor) 落 options 并重刷（对位 :276-284）。
    editor::IStyles styles;
    styles.frameColor = QColor(QStringLiteral("#123456"));
    styles.arrowColor = QColor(QStringLiteral("#654321"));
    w.style(styles);
    QApplication::processEvents();
    // widget 仍显示（style 不隐藏）。
    CHECK(w.isVisible());

    w.hide();
    CHECK_FALSE(w.isVisible());
}

TEST_CASE("editor zoneWidget: keepEditorSelection 与选区设置（对位 :471-474）")
{
    QTemporaryDir dir;
    (void)zoneTestApp();
    const auto ref = makeRef(dir, "sel.lua", QByteArray("local x = 1\n").repeated(10));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    editor.resize(400, 300);
    editor.show();
    QApplication::processEvents();

    // 默认 keepEditorSelection=false：show 把选区设为锚定 range。
    {
        TestZoneWidget w(&editor);
        w.create();
        w.show(editor::core::Range(3, 1, 3, 1), 4);
        QApplication::processEvents();
        const sptr_t anchor = editor.send(SCI_GETSELECTIONSTART);
        const sptr_t expected = editor.send(SCI_POSITIONFROMLINE, 2); // 行 3 起始（0 基 2）
        CHECK(anchor == expected);
    }
    // keepEditorSelection=true：原选区保留。
    {
        editor::IOptions opts;
        opts.keepEditorSelection = true;
        editor.send(SCI_SETSEL, 0, 5);
        TestZoneWidget w(&editor, opts);
        w.create();
        w.show(editor::core::Range(5, 1, 5, 1), 4);
        QApplication::processEvents();
        CHECK(editor.send(SCI_GETSELECTIONSTART) == 0);
        CHECK(editor.send(SCI_GETSELECTIONEND) == 5);
    }
}
