// test_editor_basic_interactions.cpp —— E2-C3 八单元批量回归：
// fontZoom / caretOperations / anchorSelect / insertFinalNewLine / toggleTabFocusMode /
// wordPartOperations / unusualLineTerminators / inPlaceReplace。
// 模式沿用 test_editor_bracket_matching（QApplication 静态实例 + offscreen + TestEditor 基座）。

#include <QApplication>
#include <QTemporaryDir>
#include <QFile>

#include "doctest_compat.h"
#include "platform/commands/common/commands.h"
#include "editor/browser/config/tabFocus.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/config/editorZoom.h"
#include "editor/common/core/selection.h"
#include "editor/contrib/anchorSelect/browser/anchorSelect.h"
#include "editor/contrib/caretOperations/browser/caretOperations.h"
#include "editor/contrib/fontZoom/browser/fontZoom.h"
#include "editor/contrib/inPlaceReplace/browser/inPlaceReplace.h"
#include "editor/contrib/toggleTabFocusMode/browser/toggleTabFocusMode.h"
#include "editor/contrib/unusualLineTerminators/browser/unusualLineTerminators.h"
#include "Scintilla.h"

namespace {

namespace scintillaeditor = nextpilot::plotscope::scintillaeditor;
namespace editorconfig = nextpilot::plotscope::editor::config;
namespace editor = nextpilot::plotscope::editor;
namespace workbench = nextpilot::plotscope::workbench;

QApplication *app()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication application(_argc, _argv);
    return &application;
}

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("bi.cpp")};
}

struct Fixture
{
    Fixture() { (void)app(); }
};

QVariant runCommand(const QString &id, const QVariantMap &args = QVariantMap())
{
    return nextpilot::plotscope::commands::commandsRegistry().executeById(id, args, nullptr);
}

struct TestEditor : Fixture
{
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "bi.cpp", text))
    {
        editor.applyModelText(text);
        editor.show();
        QApplication::processEvents();
        editor::EditorCommand::setEditorProvider(
            [this]() -> scintillaeditor::ScintillaEditorWidget * { return &editor; });
    }
    ~TestEditor() { editor::EditorCommand::setEditorProvider({}); }
    QTemporaryDir dir;
    workbench::IResourceEditorInput ref;
    scintillaeditor::ScintillaEditorWidget editor{nullptr, ref, nullptr, nullptr, nullptr};
};

} // namespace

// ---- fontZoom（对位 fontZoom.ts 三动作 + editorZoom.ts 状态面） ----

TEST_CASE("fontZoom：EditorZoom 状态面夹紧 + 监听广播 + 三动作")
{
    editorconfig::EditorZoom::instance().setZoomLevel(0);
    int fired = -1;
    editorconfig::EditorZoom::instance().addZoomListener([&fired](int level) { fired = level; });

    // 对位 editorZoom.ts:32 夹紧 [-5, 20]。
    editorconfig::EditorZoom::instance().setZoomLevel(100);
    CHECK(editorconfig::EditorZoom::instance().getZoomLevel() == 20);
    editorconfig::EditorZoom::instance().setZoomLevel(-100);
    CHECK(editorconfig::EditorZoom::instance().getZoomLevel() == -5);
    editorconfig::EditorZoom::instance().setZoomLevel(0);

    // 对位 :33 同值早退、:35 变更广播。
    fired = -1;
    editorconfig::EditorZoom::instance().setZoomLevel(0); // 同值：不广播
    CHECK(fired == -1);
    editorconfig::EditorZoom::instance().setZoomLevel(2);
    CHECK(fired == 2);

    // 三动作经命令面驱动（对位 :23/:35/:47）。
    TestEditor t("x = 1\n");
    runCommand(QStringLiteral("editor.action.fontZoomIn"));
    CHECK(editorconfig::EditorZoom::instance().getZoomLevel() == 3);
    CHECK(static_cast<int>(t.editor.send(SCI_GETZOOM)) == 3); // widget SCI_SETZOOM 应用
    runCommand(QStringLiteral("editor.action.fontZoomReset"));
    CHECK(editorconfig::EditorZoom::instance().getZoomLevel() == 0);
    runCommand(QStringLiteral("editor.action.fontZoomOut"));
    CHECK(editorconfig::EditorZoom::instance().getZoomLevel() == -1);
    editorconfig::EditorZoom::instance().setZoomLevel(0);
}

TEST_CASE("fontZoom：贡献注册面（对位 fontZoom.ts:53-55 三 registerEditorAction）")
{
    bool found = false;
    for (editor::EditorAction *action : editor::EditorExtensionsRegistry::getEditorActions())
        if (action->id == QStringLiteral("editor.action.fontZoomIn"))
            found = true;
    CHECK(found);
}

// ---- caretOperations：transposeLetters（对位 transpose.ts:20-78） ----

TEST_CASE("caretOperations：transposeLetters 行中/行末/边界")
{
    // 行中换位（基准 :63-65 endPosition = 右邻；:71 ReplaceCommand → 光标落 endPosition）：
    // "abcd" 光标字节 3（c 与 d 之间）→ [2,4) "cd"→"dc"，光标落 4。
    TestEditor t("abcd\n");
    t.editor.send(SCI_SETSEL, 3, 3);
    runCommand(QStringLiteral("editor.action.transposeLetters"));
    CHECK(t.editor.content() == QByteArray("abdc\n"));
    CHECK(static_cast<int>(t.editor.send(SCI_GETCURRENTPOS)) == 4);

    // 行末换位（基准 endPosition = 光标本身）：光标字节 3 → [1,3) "bc"→"cb"，光标仍在 3。
    TestEditor t2("abc");
    t2.editor.send(SCI_SETSEL, 3, 3);
    runCommand(QStringLiteral("editor.action.transposeLetters"));
    CHECK(t2.editor.content() == QByteArray("acb"));
    CHECK(static_cast<int>(t2.editor.send(SCI_GETCURRENTPOS)) == 3);

    // 文件首行列 1 无操作（基准 :54）。
    TestEditor t3("abcd");
    t3.editor.send(SCI_SETSEL, 0, 0);
    runCommand(QStringLiteral("editor.action.transposeLetters"));
    CHECK(t3.editor.content() == QByteArray("abcd"));

    // 单字符行（基准 :54 column==2 && lastColumn==2 → 字节列 1 且行长 1）无操作。
    TestEditor t4("a\nbcd");
    t4.editor.send(SCI_SETSEL, 1, 1);
    runCommand(QStringLiteral("editor.action.transposeLetters"));
    CHECK(t4.editor.content() == QByteArray("a\nbcd"));

    // 有选区无操作（基准 :48 selection.isEmpty 检查 → 非空跳过）。
    TestEditor t5("abcd");
    t5.editor.send(SCI_SETSEL, 1, 3);
    runCommand(QStringLiteral("editor.action.transposeLetters"));
    CHECK(t5.editor.content() == QByteArray("abcd"));
}

// ---- caretOperations：moveCaret（对位 moveCaretCommand.ts / caretOperations.ts:46-66） ----

TEST_CASE("caretOperations：moveCaretLeft/Right 选区字符搬移")
{
    // left：字符 ' '（选区前一位）搬到选区之后（基准 :29-33），选区整体 -1（:48-49）。
    TestEditor t("hello world");
    t.editor.send(SCI_SETSEL, 6, 11);
    runCommand(QStringLiteral("editor.action.moveCarretLeftAction"));
    CHECK(t.editor.content() == QByteArray("helloworld "));
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONSTART)) == 5);
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONEND)) == 10);

    // right：字符 ' '（选区后一位）搬到选区之前（基准 :34-38 取证 moveCaretCommand.ts
    // —— delete [end,end+1) + insert at startColumn）→ " helloworld"，选区整体 +1（:51-52）。
    TestEditor t2("hello world");
    t2.editor.send(SCI_SETSEL, 0, 5);
    runCommand(QStringLiteral("editor.action.moveCarretRightAction"));
    CHECK_MESSAGE(t2.editor.content() == QByteArray(" helloworld"), t2.editor.content().toHex().constData());
    CHECK(static_cast<int>(t2.editor.send(SCI_GETSELECTIONSTART)) == 1);
    CHECK(static_cast<int>(t2.editor.send(SCI_GETSELECTIONEND)) == 6);

    // 边界：选区起于行首（基准 :26）/ 止于行末（基准 :28）无操作；空选区无操作（:21）。
    TestEditor t3("abc");
    t3.editor.send(SCI_SETSEL, 0, 2);
    CHECK_FALSE(editor::moveCaretLeft(&t3.editor));
    t3.editor.send(SCI_SETSEL, 1, 3);
    CHECK_FALSE(editor::moveCaretRight(&t3.editor));
    t3.editor.send(SCI_SETSEL, 1, 1);
    CHECK_FALSE(editor::moveCaretLeft(&t3.editor));
    CHECK(t3.editor.content() == QByteArray("abc"));
}

// ---- insertFinalNewLine（对位 insertFinalNewLine.ts:35-39 无条件插入语义） ----

TEST_CASE("insertFinalNewLine：文档末尾插入 EOL + 选区保持")
{
    TestEditor t("hello");
    t.editor.send(SCI_SETSEL, 2, 4);
    runCommand(QStringLiteral("editor.action.insertFinalNewLine"));
    CHECK(t.editor.content() == QByteArray("hello\n"));
    // 选区保持（基准 trackSelection 保位语义）。
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONSTART)) == 2);
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONEND)) == 4);

    // 已有行尾 EOL：继续插入（基准无条件语义一比一）。
    TestEditor t2("hi\n");
    runCommand(QStringLiteral("editor.action.insertFinalNewLine"));
    CHECK(t2.editor.content() == QByteArray("hi\n\n"));
}

// ---- anchorSelect（对位 anchorSelect.ts SelectionAnchorController 四动作） ----

TEST_CASE("anchorSelect：set/goTo/selectFrom/cancel 全链路")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    auto *controller = editor::SelectionAnchorController::get(&t.editor);
    REQUIRE(controller != nullptr);

    // 锚点未设置时 goto/selectFrom 无操作（基准 decorationId 判空）。
    t.editor.send(SCI_GOTOPOS, 8);
    controller->goToSelectionAnchor();
    CHECK(static_cast<int>(t.editor.send(SCI_GETCURRENTPOS)) == 8);
    CHECK_FALSE(controller->isAnchorSet());

    // set：锚点落当前光标（基准 :48-53 + context key 置位）。
    t.editor.send(SCI_GOTOPOS, 2);
    controller->setSelectionAnchor();
    CHECK(controller->isAnchorSet());

    // goTo：光标跳锚点（基准 :70 setPosition）。
    t.editor.send(SCI_GOTOPOS, 12);
    controller->goToSelectionAnchor();
    CHECK(static_cast<int>(t.editor.send(SCI_GETCURRENTPOS)) == 2);

    // selectFrom：锚点 → 光标选区 + 锚点取消（基准 :80-83）。
    t.editor.send(SCI_GOTOPOS, 10);
    controller->setSelectionAnchor();
    t.editor.send(SCI_GOTOPOS, 14);
    controller->selectFromAnchorToCursor();
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONSTART)) == 10);
    CHECK(static_cast<int>(t.editor.send(SCI_GETSELECTIONEND)) == 14);
    CHECK_FALSE(controller->isAnchorSet());

    // set → cancel：清除（基准 :86-92）。
    t.editor.send(SCI_GOTOPOS, 4);
    controller->setSelectionAnchor();
    controller->cancelSelectionAnchor();
    CHECK_FALSE(controller->isAnchorSet());

    // 四动作命令面驱动（对位 :110/:121/:135/:147）。
    runCommand(QStringLiteral("editor.action.setSelectionAnchor"));
    CHECK(controller->isAnchorSet());
    runCommand(QStringLiteral("editor.action.cancelSelectionAnchor"));
    CHECK_FALSE(controller->isAnchorSet());
}

// ---- toggleTabFocusMode（对位 toggleTabFocusMode.ts:34-41 + tabFocus.ts） ----

TEST_CASE("toggleTabFocusMode：全局 TabFocus 切换 + 动作命令面")
{
    // 命令执行需聚焦编辑器承载（EditorProvider 注入）。
    TestEditor t("x = 1\n");
    // 对位 tabFocus.ts 默认 false；切换动作对位 :35-36。
    editor::TabFocus::setTabFocusMode(false);
    runCommand(QStringLiteral("editor.action.toggleTabFocusMode"));
    CHECK(editor::TabFocus::getTabFocusMode() == true);
    runCommand(QStringLiteral("editor.action.toggleTabFocusMode"));
    CHECK(editor::TabFocus::getTabFocusMode() == false);

    // 监听广播（载体差异 1）。
    bool fired = false;
    editor::TabFocus::addTabFocusListener([&fired](bool v) { fired = v; });
    editor::TabFocus::setTabFocusMode(true);
    CHECK(fired == true);
    editor::TabFocus::setTabFocusMode(false);
}

// ---- wordPartOperations（对位 wordPartOperations.ts 六命令 + 两别名） ----

TEST_CASE("wordPartOperations：cursorWordPartLeft/Right camel 子词导航")
{
    // "fooBarBaz"：f0 o1 o2 B3 a4 r5 B6 a7 z8；光标 6（'B' of Baz）→ 左子词段首 3。
    TestEditor t("fooBarBaz\n");
    t.editor.send(SCI_SETSEL, 6, 6);
    runCommand(QStringLiteral("cursorWordPartLeft"));
    CHECK(static_cast<int>(t.editor.send(SCI_GETCURRENTPOS)) == 3);
    // 光标 3 → 左出词首（Scintilla 语义：移到 0）。
    runCommand(QStringLiteral("cursorWordPartLeft"));
    CHECK(static_cast<int>(t.editor.send(SCI_GETCURRENTPOS)) == 0);

    // 右向：光标 0 → 右子词段界。
    runCommand(QStringLiteral("cursorWordPartRight"));
    const int afterRight = static_cast<int>(t.editor.send(SCI_GETCURRENTPOS));
    CHECK(afterRight > 0);
    CHECK(afterRight < 9);
}

TEST_CASE("wordPartOperations：deleteWordPartLeft/Right 删除子词段")
{
    // deleteWordPartLeft：光标 6 → 删 [3,6) "Bar"（基准 _delete → deleteWordPartLeft）。
    TestEditor t("fooBarBaz\n");
    t.editor.send(SCI_SETSEL, 6, 6);
    runCommand(QStringLiteral("deleteWordPartLeft"));
    CHECK_MESSAGE(t.editor.content() == QByteArray("fooBaz\n"), t.editor.content().toHex().constData());

    // deleteWordPartRight：光标 3 → 删 "Bar"（对位 :34 DeleteWordPartRight）。
    TestEditor t2("fooBarBaz\n");
    t2.editor.send(SCI_SETSEL, 3, 3);
    runCommand(QStringLiteral("deleteWordPartRight"));
    CHECK_MESSAGE(t2.editor.content() == QByteArray("fooBaz\n"), t2.editor.content().toHex().constData());

    // 别名命令可达（对位 :69/:83 registerCommandAlias → 同消息双 id 注册）。
    TestEditor t3("fooBarBaz\n");
    t3.editor.send(SCI_SETSEL, 6, 6);
    runCommand(QStringLiteral("cursorWordPartStartLeft"));
    CHECK(static_cast<int>(t3.editor.send(SCI_GETCURRENTPOS)) == 3);
}

// ---- unusualLineTerminators（对位 unusualLineTerminators.ts 探测器） ----

TEST_CASE("unusualLineTerminators：auto 档移除 LS/PS + off 档保留")
{
    // auto（默认）：装载含 U+2028 文本 → modified 触发检查 → 移除（基准 :70）。
    editor::UnusualLineTerminatorsDetector::setConfig(editor::UnusualLineTerminatorsDetector::Mode::Auto);
    {
        TestEditor t("a\xe2\x80\xa8"
                     "b\n");
        QApplication::processEvents();
        // 显式兜底（CI Release/clang 实测踩坑登记）：modified → 0ms 单发 QTimer 的被动
        // 链路在 processEvents 一次性窗口下触发时序不定（Debug/GCC 同步、Release 异步），
        // 与基准 onDidChangeModelContent → check 的同步调用面对齐，重复调用幂等
        // （containsUnusual 早退）。
        editor::UnusualLineTerminatorsDetector::get(&t.editor)->checkForUnusualLineTerminators();
        CHECK_MESSAGE(std::string(t.editor.content().toHex().constData()) == "61620a",
                      t.editor.content().toHex().constData()); // "ab\n"
    }
    // off：不移除（基准 :73-75）。
    editor::UnusualLineTerminatorsDetector::setConfig(editor::UnusualLineTerminatorsDetector::Mode::Off);
    {
        TestEditor t("c\xe2\x80\xa8"
                     "d\n");
        QApplication::processEvents();
        CHECK_MESSAGE(t.editor.content() == QByteArray("c\xe2\x80\xa8"
                                                       "d\n"),
                      t.editor.content().toHex().constData());
    }
    editor::UnusualLineTerminatorsDetector::setConfig(editor::UnusualLineTerminatorsDetector::Mode::Auto);
}

TEST_CASE("unusualLineTerminators：贡献注册面（对位 :28 ID + Eager 实例化）")
{
    TestEditor t("plain text\n");
    CHECK(editor::UnusualLineTerminatorsDetector::get(&t.editor) != nullptr);
}

// ---- inPlaceReplace（对位 inPlaceReplace.ts Controller + 两动作） ----

TEST_CASE("inPlaceReplace：数值 ±1（本地 valueSet 承载，载体差异 1 数值分支）")
{
    TestEditor t("count = 42 end\n");
    // 光标在 "42"（字节 8-10）。
    t.editor.send(SCI_SETSEL, 8, 10);
    auto *controller = editor::InPlaceReplaceController::get(&t.editor);
    REQUIRE(controller != nullptr);
    controller->run(true); // 对位 :155 inPlaceReplace.down → next
    CHECK(t.editor.content() == QByteArray("count = 43 end\n"));
    controller->run(false); // 对位 :135 inPlaceReplace.up → previous
    CHECK(t.editor.content() == QByteArray("count = 42 end\n"));
}

TEST_CASE("inPlaceReplace：无选区时词承载 + 单行校验")
{
    // 无选区：取光标词（基准 worker 词分支）。
    TestEditor t("value: 7;\n");
    t.editor.send(SCI_GOTOPOS, 8);
    auto *controller = editor::InPlaceReplaceController::get(&t.editor);
    REQUIRE(controller != nullptr);
    controller->run(true);
    CHECK(t.editor.content() == QByteArray("value: 8;\n"));

    // 跨行选区不接受（基准 :52-56）。
    TestEditor t2("a\nb\n");
    t2.editor.send(SCI_SETSEL, 0, 3);
    controller = editor::InPlaceReplaceController::get(&t2.editor);
    REQUIRE(controller != nullptr);
    controller->run(true);
    CHECK(t2.editor.content() == QByteArray("a\nb\n"));
}

TEST_CASE("inPlaceReplace：贡献注册面 + 两动作命令面（对位 :182/:184-185）")
{
    TestEditor t("count = 1 end\n");
    CHECK(editor::InPlaceReplaceController::get(&t.editor) != nullptr);
    t.editor.send(SCI_SETSEL, 8, 9);
    runCommand(QStringLiteral("editor.action.inPlaceReplace.up"));
    CHECK(t.editor.content() == QByteArray("count = 0 end\n"));
    runCommand(QStringLiteral("editor.action.inPlaceReplace.down"));
    CHECK(t.editor.content() == QByteArray("count = 1 end\n"));
}

#include <cstdio>
