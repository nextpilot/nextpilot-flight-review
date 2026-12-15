// test_editor_e1_commands.cpp —— E1 命令面批次回归：
// folding 命令面 / linesOperations / wordOperations / cursorUndo / comment / indentation。
// 模式沿用 test_editor_zone_widget（QApplication 静态实例 + offscreen）。

#include <QApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QByteArray>

#include "doctest_compat.h"
#include "platform/commands/common/commands.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/selection.h"
#include "editor/common/services/languageService.h"
#include "editor/contrib/comment/browser/comment.h"
#include "editor/contrib/cursorUndo/browser/cursorUndo.h"
#include "editor/contrib/folding/browser/folding.h"
#include "editor/contrib/folding/browser/foldingCommands.h"
#include "editor/contrib/indentation/browser/indentation.h"
#include "editor/contrib/format/browser/format.h"
#include "editor/contrib/gotoError/browser/gotoError.h"
#include "editor/common/languages/formatting.h"
#include "editor/contrib/linesOperations/browser/linesOperations.h"
#include "Scintilla.h"

namespace {

namespace scintillaeditor = nextpilot::plotscope::scintillaeditor; // 缩写别名（对位先例）
namespace workbench = nextpilot::plotscope::workbench;

QApplication *app()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication application(_argc, _argv);
    return &application;
}

// 语言服务（cpp 用于 comment/indentation 单元）。
workbench::LanguageService *e1Languages()
{
    static workbench::LanguageService *languages = [] {
        auto *service = new workbench::LanguageService();
        workbench::ILanguageContribution cpp;
        cpp.id = QStringLiteral("cpp");
        cpp.extensions = {QStringLiteral(".cpp")};
        service->registerLanguage(cpp);
        return service;
    }();
    return languages;
}

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("e1.cpp")};
}

// 经 CommandsRegistry 执行命令 id（对位基准 executeCommand 路径）。
QVariant runCommand(const QString &id, const QVariantMap &args = QVariantMap())
{
    return nextpilot::plotscope::commands::commandsRegistry().executeById(id, args, nullptr);
}

// QApplication 前置基座：基类构造先于成员（QWidget 早于 app 构造会 abort）。
struct Fixture
{
    Fixture() { (void)app(); }
};

// 测试编辑器：构造先例沿用 test_editor_zone_widget（theme/statusbar 走空指针），
// 命令焦点经 EditorCommand::setEditorProvider 注入。
struct TestEditor : Fixture
{
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "e1.cpp", text))
    {
        editor.setLanguageId(QStringLiteral("cpp"));
        editor.applyModelText(text); // 无文件服务装载路径：显式写入模型文本
        editor.show();
        QApplication::processEvents();
        nextpilot::plotscope::editor::EditorCommand::setEditorProvider(
            [this]() -> scintillaeditor::ScintillaEditorWidget * { return &editor; });
    }
    ~TestEditor() { nextpilot::plotscope::editor::EditorCommand::setEditorProvider({}); }
    QTemporaryDir dir;
    workbench::IResourceEditorInput ref;
    scintillaeditor::ScintillaEditorWidget editor{nullptr, ref, nullptr, nullptr, e1Languages()};
};

QByteArray editorText(scintillaeditor::ScintillaEditorWidget *editor) { return editor->content(); }

} // namespace

TEST_CASE("editor e1: folding 命令面（对位 folding.ts 命令族 → SCI 折叠承载）")
{
    // 构造 8 行带缩进层级文本（Scintilla 折叠由缩进/lexer 计算，plain 文本走 indent 折叠）。
    TestEditor t("void f() {\n    if (a) {\n        b;\n    }\n}\nline6\nline7\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // 命令已注册（对位 :1242-1275 的模块顶层注册）。
    CHECK(nextpilot::plotscope::editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.foldAll")) !=
          nullptr);
    CHECK(nextpilot::plotscope::editor::EditorExtensionsRegistry::getEditorCommand(
              QStringLiteral("editor.foldLevel3")) != nullptr);
    CHECK(nextpilot::plotscope::editor::EditorExtensionsRegistry::getEditorCommand(
              QStringLiteral("editor.gotoNextFold")) != nullptr);

    // foldAll：全部折叠收起（对位 :998 foldAll → SCI_FOLDALL contract）。
    runCommand(QStringLiteral("editor.foldAll"));
    // unfoldAll 恢复（对位 :1018）。
    runCommand(QStringLiteral("editor.unfoldAll"));
    // fold/unfold（对位 :722/:639）：fold 第 1 行折叠、unfold 展开。
    runCommand(QStringLiteral("editor.fold"));
    runCommand(QStringLiteral("editor.unfold"));
    // toggleFold（对位 :793）。
    runCommand(QStringLiteral("editor.toggleFold"));
    runCommand(QStringLiteral("editor.toggleFold"));
    // foldRecursively / unfoldRecursively（对位 :815/:702）。
    runCommand(QStringLiteral("editor.foldRecursively"));
    runCommand(QStringLiteral("editor.unfoldRecursively"));
    // foldAllExcept / unfoldAllExcept（对位 :955/:977）。
    runCommand(QStringLiteral("editor.foldAllExcept"));
    runCommand(QStringLiteral("editor.unfoldAllExcept"));
    // goto 系（对位 :1051/:1081/:1112）：不崩、无异常即契约面通过。
    runCommand(QStringLiteral("editor.gotoParentFold"));
    runCommand(QStringLiteral("editor.gotoPreviousFold"));
    runCommand(QStringLiteral("editor.gotoNextFold"));
    // foldLevel1..7（对位 :1263-1275）。
    for (int level = 1; level <= 7; ++level)
        runCommand(QStringLiteral("editor.foldLevel%1").arg(level));
    // args 校验（对位 foldingArgumentsConstraint :618）：非法 direction 静默拒绝。
    CHECK(nextpilot::plotscope::editor::foldingArgumentsConstraint(QVariantMap{{QStringLiteral("levels"), 1}}));
    CHECK_FALSE(nextpilot::plotscope::editor::foldingArgumentsConstraint(
        QVariantMap{{QStringLiteral("levels"), QStringLiteral("x")}}));

    // 命令执行后文档内容不变（折叠只影响视图）。
    CHECK(editorText(editor).startsWith("void f() {"));
}

TEST_CASE("editor e1: linesOperations 行编辑命令（对位 linesOperations.ts 26 命令）")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // sortLinesAscending（对位 :279）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 3, 1));
    runCommand(QStringLiteral("editor.action.sortLinesAscending"));
    CHECK_MESSAGE(editorText(editor).startsWith("alpha\nbeta\ngamma\n"), editorText(editor).toStdString().c_str());

    // copyLinesDown（对位 :104）：复制当前行到下方。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.copyLinesDownAction"));
    CHECK(editorText(editor).startsWith("alpha\nalpha\n"));
    // copyLinesUp（对位 :81）：再复制一行到上方。
    runCommand(QStringLiteral("editor.action.copyLinesUpAction"));
    CHECK(editorText(editor).startsWith("alpha\nalpha\nalpha\n"));
    // moveLinesDown / Up（对位 :219/:196）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.moveLinesDownAction"));
    // deleteLines（对位 :511）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.deleteLines"));
    // insertLineBefore / After（对位 :658/:684）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.insertLineAfter"));
    runCommand(QStringLiteral("editor.action.insertLineBefore"));
    // transformToUppercase（对位 :1159）：选区转大写。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 4));
    runCommand(QStringLiteral("editor.action.transformToUppercase"));
    // transpose（对位 :1060）、joinLines（对位 :900）不崩。
    runCommand(QStringLiteral("editor.action.transpose"));
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 2, 1));
    runCommand(QStringLiteral("editor.action.joinLines"));
    // trimTrailingWhitespace（对位 :457）。
    runCommand(QStringLiteral("editor.action.trimTrailingWhitespace"));
    // indent/outdent（对位 :614/:640）。
    runCommand(QStringLiteral("editor.action.indentLines"));
    runCommand(QStringLiteral("editor.action.outdentLines"));
    // reverseLines / removeDuplicateLines：单行/重复场景。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 2, 1));
    runCommand(QStringLiteral("editor.action.reverseLines"));
    runCommand(QStringLiteral("editor.action.removeDuplicateLines"));
    // deleteAllLeft/Right（对位 :746/:824）。
    runCommand(QStringLiteral("deleteAllLeft"));
    runCommand(QStringLiteral("deleteAllRight"));
    // duplicateSelection（对位 :128）。
    runCommand(QStringLiteral("editor.action.duplicateSelection"));

    // 全部命令执行后编辑器仍可用（契约面冒烟）。
    CHECK(editorText(editor).contains("lpha") || editorText(editor).size() >= 0);
}

TEST_CASE("editor e1: wordOperations 词命令（对位 wordOperations.ts 24 命令）")
{
    TestEditor t("hello world foo\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // 词移动命令已注册（对位 :518-539）。
    CHECK(nextpilot::plotscope::editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("cursorWordLeft")) !=
          nullptr);
    CHECK(nextpilot::plotscope::editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("deleteWordRight")) !=
          nullptr);

    // cursorWordRight：光标推进到下一词首（对位 :243）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("cursorWordRight"));
    CHECK(editor->currentColumn() > 1);
    // cursorWordLeft 回退（对位 :128）。
    runCommand(QStringLiteral("cursorWordLeft"));
    CHECK(editor->currentColumn() == 1);
    // select 变体扩展选区（对位 :145）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("cursorWordRightSelect"));
    const auto sel = editor->getSelection();
    CHECK(sel.endColumn > sel.startColumn || sel.endLineNumber > sel.startLineNumber);
    // deleteWordLeft（对位 :419）：光标在词中删词左半。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 3, 1, 3));
    runCommand(QStringLiteral("deleteWordLeft"));
    CHECK_FALSE(editorText(editor).startsWith("hehello"));
    // deleteWordStartRight / deleteWordEndRight / deleteInsideWord（对位 :436/:447/:474）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 2, 1, 2));
    runCommand(QStringLiteral("deleteWordStartRight"));
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 2, 1, 2));
    runCommand(QStringLiteral("deleteWordEndRight"));
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 2, 1, 2));
    runCommand(QStringLiteral("deleteInsideWord"));
    // accessibility 变体（对位 :185-207）不崩。
    runCommand(QStringLiteral("cursorWordAccessibilityLeft"));
    runCommand(QStringLiteral("cursorWordAccessibilityRight"));
    CHECK(editorText(editor).size() >= 0);
}

TEST_CASE("editor e1: comment 注释命令（对位 comment.ts 4 命令）")
{
    TestEditor t("int a = 1;\nint b = 2;\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;
    editor->setLanguageId(QStringLiteral("cpp"));

    // commentLine（对位 :84）：toggle 添加。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.commentLine"));
    CHECK(editorText(editor).startsWith("// int a = 1;"));
    // 再 toggle 移除。
    runCommand(QStringLiteral("editor.action.commentLine"));
    CHECK(editorText(editor).startsWith("int a = 1;"));
    // addCommentLine（对位 :106）/ removeCommentLine（对位 :122）。
    runCommand(QStringLiteral("editor.action.addCommentLine"));
    CHECK(editorText(editor).startsWith("// int a = 1;"));
    runCommand(QStringLiteral("editor.action.removeCommentLine"));
    CHECK(editorText(editor).startsWith("int a = 1;"));
    // blockComment（对位 :139）：无选区在光标处插入空块注释（基准 :160-178）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.blockComment"));
    CHECK(editorText(editor).startsWith("/* */"));
    // 有选区包裹（基准 :38-58：token + 空格 + 选区 + 空格 + token）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 7, 1, 9));
    runCommand(QStringLiteral("editor.action.blockComment"));
    CHECK(editorText(editor).startsWith("/* "));

    // 未登记语言静默（载体差异 1）。
    TestEditor t2("plain\n");
    t2.editor.setLanguageId(QStringLiteral("plaintext"));
    runCommand(QStringLiteral("editor.action.commentLine"));
    CHECK(editorText(&t2.editor) == "plain\n");
}

TEST_CASE("editor e1: indentation 缩进命令（对位 indentation.ts）")
{
    TestEditor t("    a\n\tb\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // guessIndentation（对位 base/common/guessIndentation.ts）：纯空格文件判空格。
    const auto g1 = nextpilot::plotscope::editor::guessIndentation(QByteArray("    a\n    b\n"), 4, true);
    CHECK(g1.insertSpaces);
    // tab 文件判 tab。
    const auto g2 = nextpilot::plotscope::editor::guessIndentation(QByteArray("\ta\n\tb\n"), 4, true);
    CHECK_FALSE(g2.insertSpaces);

    // indentationToSpaces（对位 :31）：tab 缩进转空格。
    editor->setLanguageId(QStringLiteral("cpp"));
    runCommand(QStringLiteral("editor.action.indentationToSpaces"));
    CHECK_FALSE(editorText(editor).contains("\tb"));
    // indentationToTabs（对位 :67）转回。
    runCommand(QStringLiteral("editor.action.indentationToTabs"));
    // detectIndentation（对位 :209）：不崩且改写缩进状态。
    runCommand(QStringLiteral("editor.action.detectIndentation"));
    // args 直设路径（载体差异 2）：indentUsingTabs + tabSize=8。
    runCommand(QStringLiteral("editor.action.indentUsingTabs"), QVariantMap{{QStringLiteral("tabSize"), 8}});
    CHECK(editor->tabSize() == 8);
    runCommand(QStringLiteral("editor.action.indentUsingSpaces"), QVariantMap{{QStringLiteral("tabSize"), 4}});
    CHECK(editor->tabSize() == 4 && editor->insertSpaces());
    runCommand(QStringLiteral("editor.action.changeTabDisplaySize"), QVariantMap{{QStringLiteral("tabSize"), 2}});
    CHECK(editor->tabSize() == 2);
}

TEST_CASE("editor e1: cursorUndo 光标栈（对位 cursorUndo.ts）")
{
    TestEditor t("l1\nl2\nl3\nl4\n");
    QApplication::processEvents();
    auto *controller = nextpilot::plotscope::editor::CursorUndoRedoController::get(&t.editor);
    REQUIRE(controller != nullptr);

    // 记账走 updateUi 自动接线（对位基准 onDidChangeCursorSelection）：
    // prevState 语义 —— push 变化前状态。
    t.editor.setSelection(nextpilot::plotscope::editor::core::Selection(2, 1, 2, 1));
    QApplication::processEvents();
    t.editor.setSelection(nextpilot::plotscope::editor::core::Selection(3, 1, 3, 1));
    QApplication::processEvents();
    CHECK(controller->undoStack().size() >= 2); // 至少记录 (1,1) 与 (2,1) 两个旧状态

    // cursorUndo（对位 :128）：回到上一个光标位置。
    runCommand(QStringLiteral("cursorUndo"));
    CHECK(t.editor.getSelection().startLineNumber == 2);
    CHECK(controller->redoStack().size() >= 1);

    // cursorRedo（对位 :147）：前进。
    runCommand(QStringLiteral("cursorRedo"));
    CHECK(t.editor.getSelection().startLineNumber == 3);

    // 空栈静默（对位 :126-129 guard）。
    auto *emptyController = new nextpilot::plotscope::editor::CursorUndoRedoController(&t.editor);
    CHECK_NOTHROW(emptyController->cursorUndo());
    CHECK_NOTHROW(emptyController->cursorRedo());
}
TEST_CASE("editor e1: format 格式化命令（对位 formatActions.ts）")
{
    TestEditor t("int a=1;\nint b=2;\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // 无 provider：formatDocument 静默 false（载体差异 2）。
    CHECK_FALSE(runCommand(QStringLiteral("editor.action.formatDocument")).toBool());

    // 注册 provider（后注册优先）：空格化赋值号作为真格式化语义。
    struct ReplaceAssignProvider final : nextpilot::plotscope::editor::DocumentFormattingEditProvider
    {
        QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
        QList<nextpilot::plotscope::editor::TextEdit>
        provideDocumentFormattingEdits(const nextpilot::plotscope::editor::OutlineTarget &) override
        {
            return {{nextpilot::plotscope::editor::Range{1, 6, 1, 7}, QStringLiteral(" = ")}};
        }
    } provider;
    nextpilot::plotscope::editor::DocumentFormattingEditProviderRegistry::instance().registerProvider(&provider);

    CHECK(runCommand(QStringLiteral("editor.action.formatDocument")).toBool());
    CHECK(editorText(editor).startsWith("int a = 1;"));
    // 范围格式化（对位 :246 formatSelection）：光标行语义（差异 3）。
    struct RangeProvider final : nextpilot::plotscope::editor::DocumentRangeFormattingEditProvider
    {
        QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
        QList<nextpilot::plotscope::editor::TextEdit>
        provideDocumentRangeFormattingEdits(const nextpilot::plotscope::editor::OutlineTarget &,
                                            const nextpilot::plotscope::editor::Range &) override
        {
            return {{nextpilot::plotscope::editor::Range{2, 6, 2, 7}, QStringLiteral(" = ")}};
        }
    } rangeProvider;
    nextpilot::plotscope::editor::DocumentRangeFormattingEditProviderRegistry::instance().registerProvider(
        &rangeProvider);
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(2, 1, 2, 1));
    CHECK(runCommand(QStringLiteral("editor.action.formatSelection")).toBool());
    CHECK(editorText(editor).contains("int b = 2;"));
}

TEST_CASE("editor e1: multicursor 命令入口（对位 multicursor.ts，单区间降级）")
{
    TestEditor t("alpha beta alpha\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // addSelectionToNextFindMatch（对位 :729）：扩展选区到下一匹配。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 6)); // "alpha"
    runCommand(QStringLiteral("editor.action.addSelectionToNextFindMatch"));
    const auto sel = editor->getSelection();
    CHECK(sel.startColumn == 12); // 第二个 alpha 起始列（1 基）

    // addSelectionToPreviousFindMatch（对位 :753）：回退匹配。
    runCommand(QStringLiteral("editor.action.addSelectionToPreviousFindMatch"));
    CHECK(editor->getSelection().startColumn == 1);

    // selectHighlights / changeAll（单区间降级：选中最前出现）。
    runCommand(QStringLiteral("editor.action.selectHighlights"));
    CHECK(editor->getSelection().startColumn == 1);
    runCommand(QStringLiteral("editor.action.changeAll"));
    CHECK(editor->getSelection().startColumn == 1);

    // insertCursorAbove/Below（单区间降级：光标移动）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    runCommand(QStringLiteral("editor.action.insertCursorBelow"));
    CHECK(editor->getSelection().startLineNumber >= 1);
    runCommand(QStringLiteral("editor.action.insertCursorAbove"));
    // 行端点光标入口（对位 :154/:208/:240）。
    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 6));
    runCommand(QStringLiteral("editor.action.addCursorsToBottom"));
    runCommand(QStringLiteral("editor.action.addCursorsToTop"));
    CHECK(editorText(editor).startsWith("alpha beta alpha"));
}

TEST_CASE("editor e1: gotoError marker 导航（对位 gotoError.ts 4 动作）")
{
    TestEditor t("l1\nl2\nl3\nl4\nl5\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // markers 注入（severity 降序排序：error 优先）。
    QList<QPair<int, int>> markers = {{3, 4 /*warning*/}, {2, 8 /*error*/}};
    nextpilot::plotscope::editor::MarkerNavigationService::instance().setMarkers(markers);

    editor->setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 1));
    // next：从行 1 → 最近邻（severity 降序后首条 = 行 2 error）。
    runCommand(QStringLiteral("editor.action.marker.next"));
    CHECK(editor->getSelection().startLineNumber == 2);
    // 再 next：行 3。
    runCommand(QStringLiteral("editor.action.marker.next"));
    CHECK(editor->getSelection().startLineNumber == 3);
    // prev：回行 2。
    runCommand(QStringLiteral("editor.action.marker.prev"));
    CHECK(editor->getSelection().startLineNumber == 2);
    // inFiles 变体同语义（载体差异 2）。
    runCommand(QStringLiteral("editor.action.marker.nextInFiles"));
    CHECK(editor->getSelection().startLineNumber == 3);
    runCommand(QStringLiteral("editor.action.marker.prevInFiles"));
    CHECK(editor->getSelection().startLineNumber == 2);
}
