// test_editor_word_highlighter.cpp —— wordHighlighter 单元回归（对位 VSCode 1.148.0
// editor/contrib/wordHighlighter/browser/wordHighlighter.ts）：
// 出现处高亮（文本匹配语义）+ F7/Shift+F7 导航 + 贡献/动作注册面。
// 模式沿用 test_editor_bracket_matching（QApplication 静态实例 + offscreen + TestEditor 基座）。

#include <QApplication>
#include <QFile>
#include <QTemporaryDir>

#include "Scintilla.h"
#include "doctest_compat.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/selection.h"
#include "editor/contrib/wordHighlighter/browser/wordHighlighter.h"
#include "platform/commands/common/commands.h"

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
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("wh.cpp")};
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
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "wh.cpp", text))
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
    scintillaeditor::ScintillaEditorWidget editor{nullptr, ref, nullptr, nullptr};
};

// 对位 findMatches 的观测面：lastHighlights() 给出全部出现处区间。
} // namespace

// ---- 出现处高亮（对位 textualHighlightProvider.ts:32 + _run :675） ----

TEST_CASE("wordHighlighter 高亮：整词、大小写不敏感、跨行")
{
    TestEditor t("alpha = beta\nBeta ALPHA alphabet\nalpha\n");
    scintillaeditor::ScintillaEditorWidget *e = &t.editor;
    auto *contribution = editor::WordHighlighterContribution::get(e);
    REQUIRE(contribution != nullptr);
    editor::WordHighlighter *h = contribution->wordHighlighter();

    // 光标在首行 "alpha" 内 → 全词匹配 alpha / ALPHA（大小写不敏感），不含 "alphabet"。
    e->setSelection(editor::core::Selection::collapsed(1, 3));
    h->run();
    CHECK(h->lastWord() == QStringLiteral("alpha"));
    // 行 1 alpha、行 2 ALPHA、行 3 alpha → 3 处（"alphabet" 因整词被排除）。
    REQUIRE(h->lastHighlights().size() == 3);
    CHECK(h->lastHighlights().at(0).startLineNumber == 1);
    CHECK(h->lastHighlights().at(0).startColumn == 1);
    CHECK(h->lastHighlights().at(0).endColumn == 6);
    CHECK(h->lastHighlights().at(1).startLineNumber == 2);
    CHECK(h->lastHighlights().at(1).startColumn == 6);
    CHECK(h->lastHighlights().at(2).startLineNumber == 3);
    CHECK(h->lastHighlights().at(2).startColumn == 1);

    // 光标紧贴词尾（"alpha|"）：仍高亮该词（对位 getWordAtPosition 的光标左邻语义）。
    e->setSelection(editor::core::Selection::collapsed(1, 6));
    h->run();
    CHECK(h->lastWord() == QStringLiteral("alpha"));
    CHECK(h->lastHighlights().size() == 3);

    // 光标落在空白处（无词）→ 停高亮（对位 _getWord 返回 null → _stopAll）。
    e->setSelection(editor::core::Selection::collapsed(1, 7));
    h->run();
    CHECK(h->lastHighlights().isEmpty());
    CHECK_FALSE(h->hasDecorations());

    // 非折叠选区 → 停高亮（头注差异 9）。
    e->setSelection(editor::core::Selection(1, 1, 1, 6));
    h->run();
    CHECK(h->lastHighlights().isEmpty());

    // off 模式 → 停高亮（对位 EditorOption.occurrencesHighlight = 'off'）。
    e->setSelection(editor::core::Selection::collapsed(1, 3));
    h->run();
    CHECK(h->hasDecorations());
    h->setOccurrencesHighlight(QStringLiteral("off"));
    CHECK_FALSE(h->hasDecorations());
    h->run();
    CHECK(h->lastHighlights().isEmpty());
}

// ---- F7 / Shift+F7 导航（对位 _moveNext :428 / _moveBack :447） ----

TEST_CASE("wordHighlighter 导航：moveNext / moveBack 环回")
{
    TestEditor t("alpha = beta\nBeta ALPHA\nalpha\n");
    scintillaeditor::ScintillaEditorWidget *e = &t.editor;
    auto *contribution = editor::WordHighlighterContribution::get(e);
    REQUIRE(contribution != nullptr);
    editor::WordHighlighter *h = contribution->wordHighlighter();

    e->setSelection(editor::core::Selection::collapsed(1, 1));
    h->run();
    REQUIRE(h->lastHighlights().size() == 3); // (1,1) (2,6) (3,1)

    // 从 (1,1) 前进 → (2,6)。
    contribution->moveNext();
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{2, 6}));
    // 再前进 → (3,1)。
    contribution->moveNext();
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{3, 1}));
    // 末尾回绕 → (1,1)（对位 % decorations.length）。
    contribution->moveNext();
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{1, 1}));

    // 后退 → 头部回绕到 (3,1)。
    contribution->moveBack();
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{3, 1}));
    // 再后退 → (2,6)。
    contribution->moveBack();
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{2, 6}));

    // stopHighlighting：装饰清空（对位 :932）。
    contribution->stopHighlighting();
    CHECK_FALSE(contribution->saveViewState());
    CHECK(h->lastHighlights().isEmpty());
}

// ---- 视图状态保存/恢复（对位 saveViewState :911 / restoreViewState :926） ----

TEST_CASE("wordHighlighter 视图状态：saveViewState / restoreViewState")
{
    TestEditor t("count count\n");
    scintillaeditor::ScintillaEditorWidget *e = &t.editor;
    auto *contribution = editor::WordHighlighterContribution::get(e);
    REQUIRE(contribution != nullptr);
    editor::WordHighlighter *h = contribution->wordHighlighter();

    e->setSelection(editor::core::Selection::collapsed(1, 2));
    h->run();
    CHECK(h->lastHighlights().size() == 2);
    // 对位 saveViewState：装饰是否存在。
    CHECK(contribution->saveViewState());
    // 无装饰时 restoreViewState 不动作（对位 restore 早退）。
    contribution->stopHighlighting();
    CHECK_FALSE(contribution->saveViewState());
    contribution->restoreViewState(true);
    QApplication::processEvents();
    CHECK(h->lastHighlights().isEmpty());
}

// ---- 贡献/动作注册面（对位 :1023-1026 Eager + 三 EditorAction） ----

TEST_CASE("wordHighlighter 注册面：contribution id + 三动作 id")
{
    const auto contributions = editor::EditorExtensionsRegistry::getEditorContributions();
    QStringList ids;
    for (const auto &c : contributions)
        ids << c.id;
    CHECK(ids.contains(QStringLiteral("editor.contrib.wordHighlighter")));

    QStringList actionIds;
    for (editor::EditorAction *action : editor::EditorExtensionsRegistry::getEditorActions())
        actionIds << action->id;
    CHECK(actionIds.contains(QStringLiteral("editor.action.wordHighlight.next")));
    CHECK(actionIds.contains(QStringLiteral("editor.action.wordHighlight.prev")));
    CHECK(actionIds.contains(QStringLiteral("editor.action.wordHighlight.trigger")));

    // 动作经命令注册表驱动（EditorProvider 注入）。
    TestEditor t("total total total\n");
    scintillaeditor::ScintillaEditorWidget *e = &t.editor;
    e->setSelection(editor::core::Selection::collapsed(1, 1));
    runCommand(QStringLiteral("editor.action.wordHighlight.trigger"));
    auto *contribution = editor::WordHighlighterContribution::get(e);
    REQUIRE(contribution != nullptr);
    CHECK(contribution->wordHighlighter()->lastHighlights().size() == 3);

    runCommand(QStringLiteral("editor.action.wordHighlight.next"));
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{1, 7}));
    runCommand(QStringLiteral("editor.action.wordHighlight.prev"));
    CHECK(e->getSelection().getPosition().equals(editor::core::Position{1, 1}));
}
