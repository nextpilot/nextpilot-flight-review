// test_editor_bracket_matching.cpp —— bracketMatching 单元回归：
// 纯计算面（bracketPairsImpl 三查询）+ BracketMatchingController 呈现/动作面 +
// 贡献注册面。模式沿用 test_editor_e1_c2（QApplication 静态实例 + offscreen +
// TestEditor 基座）。

#include <QApplication>
#include <QTemporaryDir>
#include <QFile>

#include "doctest_compat.h"
#include "platform/commands/common/commands.h"
#include "editor/common/services/languageService.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/selection.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsImpl.h"
#include "editor/contrib/bracketMatching/browser/bracketMatching.h"
#include "Scintilla.h"

namespace {

namespace scintillaeditor = nextpilot::plotscope::scintillaeditor;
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
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("bm.cpp")};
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
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "bm.cpp", text))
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

// ---- 纯计算面（对位 BracketPairsImpl.ts 三查询） ----

TEST_CASE("bracketMatching 纯计算：matchBracket（对位 matchBracket(position, 20)）")
{
    const QByteArray text = "fn(a, b)\n{ a{b}c }\n";
    using editor::matchBracket;

    // "fn(a, b)\n{ a{b}c }\n"：2:'(' 7:')'；第二行 9:'{' 12:'{' 14:'}' 17:'}'。
    // 开括号向后找配对。
    const auto open = matchBracket(text, 2); // '(' of "fn("
    REQUIRE(open.has_value());
    if (!open)
        return;
    CHECK(open.value().openPos == 2);
    CHECK(open.value().closePos == 7); // ')' of "fn(a, b)"

    // 闭括号向前找配对。
    const auto close = matchBracket(text, 7);
    REQUIRE(close.has_value());
    if (!close)
        return;
    CHECK(close.value().openPos == 2);
    CHECK(close.value().closePos == 7);

    // 嵌套：内层 '{b}'。
    const auto inner = matchBracket(text, 12); // '{' of "{b}"
    REQUIRE(inner.has_value());
    if (!inner)
        return;
    CHECK(inner.value().openPos == 12);
    CHECK(inner.value().closePos == 14);

    // 非括号字符 → nullopt。
    CHECK_FALSE(matchBracket(text, 3).has_value());
    // 越界 → nullopt。
    CHECK_FALSE(matchBracket(text, -1).has_value());
    CHECK_FALSE(matchBracket(text, text.size()).has_value());
    // 未配对 → nullopt。
    CHECK_FALSE(matchBracket(QByteArray("(("), 0).has_value());
    CHECK_FALSE(matchBracket(QByteArray("))"), 1).has_value());
}

TEST_CASE("bracketMatching 纯计算：findEnclosingBrackets（对位 findEnclosingBrackets(position, 20)）")
{
    // "{ a{b}c }"：0:'{' 1:' ' 2:'a' 3:'{' 4:'b' 5:'}' 6:'c' 7:' ' 8:'}'
    const QByteArray text = "{ a{b}c }";
    using editor::findEnclosingBrackets;

    // 内层内容 → 最深对。
    const auto deepest = findEnclosingBrackets(text, 4); // 'b'
    REQUIRE(deepest.has_value());
    if (!deepest)
        return;
    CHECK(deepest.value().openPos == 3);
    CHECK(deepest.value().closePos == 5);

    // 外层内容（不在内层跨度内）→ 外层对。
    const auto outer = findEnclosingBrackets(text, 6); // 'c'
    REQUIRE(outer.has_value());
    if (!outer)
        return;
    CHECK(outer.value().openPos == 0);
    CHECK(outer.value().closePos == 8);

    // 开括号本身不算内含（offset == 该对 openPos → matchBracket 职责）。
    CHECK_FALSE(findEnclosingBrackets(text, 0).has_value());
    // 光标在内层开括号上 → 仍在外层对内部（外层 openPos < offset <= closePos）。
    const auto atInnerOpen = findEnclosingBrackets(text, 3);
    REQUIRE(atInnerOpen.has_value());
    if (!atInnerOpen)
        return;
    CHECK(atInnerOpen.value().openPos == 0);
    CHECK(atInnerOpen.value().closePos == 8);
    // 闭括号本身算内含（jumpToBracket 落失配闭端 fallback 对位）。
    const auto onClose = findEnclosingBrackets(text, 5); // 内层 '}'
    REQUIRE(onClose.has_value());
    if (!onClose)
        return;
    CHECK(onClose.value().openPos == 3);
    CHECK(onClose.value().closePos == 5);
}

TEST_CASE("bracketMatching 纯计算：findNextBracket（对位 findNextBracket(position)）")
{
    const QByteArray text = "int x = (1 + 2);\n";
    using editor::findNextBracket;
    CHECK(findNextBracket(text, 0) == 8);  // '('
    CHECK(findNextBracket(text, 8) == 8);  // 含 offset 处
    CHECK(findNextBracket(text, 9) == 14); // ')'
    CHECK(findNextBracket(text, 15) == -1);
}

// ---- Controller 呈现面（对位 _updateBrackets / _recomputeBrackets） ----

TEST_CASE("bracketMatching controller：呈现面与配置分档")
{
    TestEditor t("int main()\n{\n    return 0;\n}\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;
    auto *controller = editor::BracketMatchingController::get(editor);
    REQUIRE(controller != nullptr);

    // 基准 :299-304 无焦点 → 无括号：先失焦态验证。
    editor->setFocus();
    QApplication::processEvents();

    // 光标落在 '(' 上（1 基列 9 → 字节 offset 8）。
    editor->setSelection(editor::core::Selection::collapsed(1, 9));
    controller->updateBrackets();
    REQUIRE(controller->lastBracketsData().size() == 1);
    const editor::BracketsData &data = controller->lastBracketsData().first();
    CHECK(data.position.equals(editor::core::Position{1, 9}));
    CHECK(data.hasBrackets);
    CHECK_FALSE(data.enclosing);
    CHECK(data.open.startLineNumber == 1);
    CHECK(data.open.startColumn == 9);
    CHECK(data.open.endColumn == 10);
    CHECK(data.close.startLineNumber == 1);
    CHECK(data.close.startColumn == 10);
    // ')' 为行尾字符：end 位置 = 行尾（VSCode endColumn = 行长 + 1）。
    CHECK(data.close.endLineNumber == 1);
    CHECK(data.close.endColumn == 11);

    // 非折叠选区 → 清空（基准 :325-329）。
    editor->setSelection(editor::core::Selection(1, 1, 2, 1));
    controller->updateBrackets();
    CHECK(controller->lastBracketsData().isEmpty());

    // never 模式早退（基准 :388-391）。
    editor->setSelection(editor::core::Selection::collapsed(1, 9));
    controller->setMatchBrackets(editor::MatchBrackets::Never);
    controller->updateBrackets();
    CHECK(controller->lastBracketsData().isEmpty());

    // always 模式：光标不在括号上 → enclosing fallback（'{' 第 2 行）。
    controller->setMatchBrackets(editor::MatchBrackets::Always);
    editor->setSelection(editor::core::Selection::collapsed(3, 5)); // return 前，位于 {} 内
    controller->updateBrackets();
    REQUIRE(controller->lastBracketsData().size() == 1);
    CHECK(controller->lastBracketsData().first().hasBrackets);
    CHECK(controller->lastBracketsData().first().enclosing);
    CHECK(controller->lastBracketsData().first().open.startLineNumber == 2);

    // near 模式同位置 → 无直配无 enclosing。
    controller->setMatchBrackets(editor::MatchBrackets::Near);
    controller->updateBrackets();
    REQUIRE(controller->lastBracketsData().size() == 1);
    CHECK_FALSE(controller->lastBracketsData().first().hasBrackets);
}

// ---- Controller 动作面（对位 jumpToBracket / selectToBracket / removeBrackets） ----

TEST_CASE("bracketMatching controller：jumpToBracket / selectToBracket / removeBrackets")
{
    TestEditor t("int main()\n{\n    return 0;\n}\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;
    auto *controller = editor::BracketMatchingController::get(editor);
    REQUIRE(controller != nullptr);
    editor->setFocus();
    QApplication::processEvents();

    // jumpToBracket：光标在 '('（列 9）→ 跳 ')'（列 10）（基准 :166-192）。
    editor->setSelection(editor::core::Selection::collapsed(1, 9));
    controller->jumpToBracket();
    CHECK(editor->getSelection().getPosition().equals(editor::core::Position{1, 10}));

    // 光标在 ')' → 跳 '('。
    editor->setSelection(editor::core::Selection::collapsed(1, 10));
    controller->jumpToBracket();
    CHECK(editor->getSelection().getPosition().equals(editor::core::Position{1, 9}));

    // selectToBracket(true)：光标在闭端反向选（基准 :233-241：close.end → open.start）。
    // ')' 行尾字符：close.end = 行尾位置 (1,11)。
    editor->setSelection(editor::core::Selection::collapsed(1, 10));
    controller->selectToBracket(true);
    CHECK(editor->getSelection().selectionStartLineNumber() == 1);
    CHECK(editor->getSelection().selectionStartColumn() == 11);
    CHECK(editor->getSelection().positionColumn() == 9);

    // selectToBracket(false)：内沿（基准 :230-232：open.end → close.start，单字符括号
    // 内沿两点重合于 (1,10)）。
    editor->setSelection(editor::core::Selection::collapsed(1, 9));
    controller->selectToBracket(false);
    CHECK(editor->getSelection().selectionStartColumn() == 10);
    CHECK(editor->getSelection().positionColumn() == 10);

    // removeBrackets：match 路径删两端（基准 :254-273）。
    editor->setSelection(editor::core::Selection::collapsed(1, 9));
    controller->removeBrackets();
    CHECK(editor->modelValue() == QByteArray("int main\n{\n    return 0;\n}\n"));

    // removeBrackets：enclosing 路径（光标不在括号上，'{' 承载对）。
    editor->setSelection(editor::core::Selection::collapsed(3, 5));
    controller->setMatchBrackets(editor::MatchBrackets::Always);
    controller->removeBrackets();
    CHECK(editor->modelValue() == QByteArray("int main\n\n    return 0;\n\n"));
}

TEST_CASE("bracketMatching 贡献注册面（对位 :415-417 AfterFirstRender + 三 EditorAction）")
{
    const auto contributions = editor::EditorExtensionsRegistry::getEditorContributions();
    QStringList ids;
    for (const auto &c : contributions)
        ids << c.id;
    CHECK(ids.contains(QStringLiteral("editor.contrib.bracketMatchingController")));

    // 三动作命令注册面（EditorAction::register → commandsRegistry，E1-C1 契约）。
    QStringList actionIds;
    for (editor::EditorAction *action : editor::EditorExtensionsRegistry::getEditorActions())
        actionIds << action->id;
    CHECK(actionIds.contains(QStringLiteral("editor.action.jumpToBracket")));
    CHECK(actionIds.contains(QStringLiteral("editor.action.selectToBracket")));
    CHECK(actionIds.contains(QStringLiteral("editor.action.removeBrackets")));

    // runCommand 走 EditorProvider 注入（TestEditor 基座已设）。
    TestEditor t("fn()\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;
    editor->setFocus();
    QApplication::processEvents();
    editor->setSelection(editor::core::Selection::collapsed(1, 3));
    const QVariant out = runCommand(QStringLiteral("editor.action.jumpToBracket"));
    Q_UNUSED(out);
    // "fn()"：'(' 列 3 → ')' 列 4。
    CHECK(editor->getSelection().getPosition().equals(editor::core::Position{1, 4}));
}
