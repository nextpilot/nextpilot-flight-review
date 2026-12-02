// A0-M7i：内置文本编辑器的最小可用增强（行号 / 缩进 / 括号 / 查找替换 / 高亮选型）。
// 只测编辑器自己的行为，不经过工作台装配，避免用例被壳的启动流程拖慢。
#include "workbench/common/editor/ResourceRef.h"
#include "workbench/contrib/files/browser/FindController.h"
#include "workbench/contrib/files/browser/SyntaxHighlighter.h"
#include "workbench/services/themes/common/IWorkbenchThemeService.h"
#include "workbench/contrib/files/browser/TextFileEditor.h"

#include <QApplication>
#include <QKeyEvent>
#include <QTextCursor>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextLayout>

#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                          \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

namespace {

bool writeFile(const QString &path, const QString &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(content.toUtf8());
    return true;
}

} // namespace

namespace {

// 假主题服务：只区分 light / dark 两套 keyword 色，用于验证 token 色随主题刷新。
class FakeThemeService final : public nextpilot::plotscope::workbench::IWorkbenchThemeService
{
public:
    QString currentTheme() const override { return m_id; }

    void setTheme(const QString &id) override
    {
        m_id = id;
        if (m_listener)
            m_listener(id);
    }

    QColor color(const QString &token) const override
    {
        const bool dark = m_id == QStringLiteral("dark");
        if (token == QStringLiteral("keyword"))
            return dark ? QColor(QStringLiteral("#569cd6")) : QColor(QStringLiteral("#0000ff"));
        return dark ? QColor(QStringLiteral("#d4d4d4")) : QColor(QStringLiteral("#1f1f1f"));
    }

    QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &)> listener) override
    {
        m_listener = std::move(listener);
        return QMetaObject::Connection();
    }

private:
    QString m_id = QStringLiteral("light");
    std::function<void(const QString &)> m_listener;
};

} // namespace

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    using nextpilot::plotscope::workbench::ResourceRef;
    using nextpilot::plotscope::workbench::files::SyntaxHighlighter;
    using nextpilot::plotscope::workbench::files::TextFileEditor;

    QTemporaryDir dir;
    CHECK(dir.isValid());

    // --- 高亮选型：按扩展名判定，纯文本不加规则 ---
    CHECK(SyntaxHighlighter::languageFor(QStringLiteral("a.cpp")) == QStringLiteral("cpp"));
    CHECK(SyntaxHighlighter::languageFor(QStringLiteral("a.h")) == QStringLiteral("cpp"));
    CHECK(SyntaxHighlighter::languageFor(QStringLiteral("a.json")) == QStringLiteral("json"));
    CHECK(SyntaxHighlighter::languageFor(QStringLiteral("a.md")) == QStringLiteral("markdown"));
    CHECK(SyntaxHighlighter::languageFor(QStringLiteral("a.ini")) == QStringLiteral("ini"));
    CHECK(!SyntaxHighlighter::hasRulesFor(QStringLiteral("a.txt")));
    CHECK(!SyntaxHighlighter::hasRulesFor(QString()));

    // --- 行号栏与定位 ---
    const QString samplePath = dir.filePath(QStringLiteral("sample.cpp"));
    CHECK(writeFile(samplePath, QStringLiteral("int main()\n{\n    return 0;\n}\n")));

    ResourceRef ref;
    ref.uri = samplePath;
    ref.mime = QStringLiteral("text/x-c++src");
    ref.title = QStringLiteral("sample.cpp");

    auto *editor = new TextFileEditor(ref);
    editor->resize(640, 480);
    editor->show();
    CHECK(editor->load());
    CHECK(editor->blockCount() == 5); // 末尾换行带来第 5 个空块
    CHECK(editor->lineNumbersWidth() > 0);

    editor->revealLineInCenter(3);
    CHECK(editor->textCursor().blockNumber() == 2);

    editor->revealLineInCenter(999); // 越界夹到末行
    CHECK(editor->textCursor().blockNumber() == editor->blockCount() - 1);

    editor->revealLineInCenter(-4); // 越界夹到首行
    CHECK(editor->textCursor().blockNumber() == 0);

    // 高亮确实产出了格式：正则拼错时这里会是空的。
    // 只查第二块，且把光标留在第一块，避免把「当前行底色」当成高亮结果。
    editor->setPlainText(QStringLiteral("int value = 1;\nstd::string name = \"x\";"));
    {
        QTextCursor top = editor->textCursor();
        top.movePosition(QTextCursor::Start);
        editor->setTextCursor(top);
    }
    QCoreApplication::processEvents();
    CHECK(!editor->document()->findBlockByNumber(1).layout()->formats().isEmpty());

    // --- Tab 插入 4 空格，Shift+Tab 退回 ---
    editor->setPlainText(QStringLiteral("x"));
    QTextCursor cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::Start);
    editor->setTextCursor(cursor);
    editor->setFocus();
    QTest::keyClick(editor, Qt::Key_Tab);
    CHECK(editor->toPlainText() == QStringLiteral("    x"));

    cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::Start);
    cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, 4);
    editor->setTextCursor(cursor);
    QTest::keyClick(editor, Qt::Key_Backtab);
    CHECK(editor->toPlainText() == QStringLiteral("x"));

    // --- 回车继承缩进，`{` 后多一级 ---
    editor->setPlainText(QStringLiteral("if (x) {"));
    cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    editor->setTextCursor(cursor);
    QTest::keyClick(editor, Qt::Key_Return);
    CHECK(editor->toPlainText() == QStringLiteral("if (x) {\n    "));

    editor->setPlainText(QStringLiteral("    value"));
    cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    editor->setTextCursor(cursor);
    QTest::keyClick(editor, Qt::Key_Return);
    CHECK(editor->toPlainText() == QStringLiteral("    value\n    "));

    // --- 括号自动补全与越过 ---
    // 直接用 QKeyEvent 送字符：QTest::keyClicks 依赖键盘布局映射，括号这类字符不稳。
    const auto typeChar = [](QWidget *target, const QString &text) {
        QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, text);
        QApplication::sendEvent(target, &press);
    };

    editor->setPlainText(QString());
    cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::Start);
    editor->setTextCursor(cursor);
    typeChar(editor, QStringLiteral("("));
    CHECK(editor->toPlainText() == QStringLiteral("()"));
    CHECK(editor->textCursor().position() == 1); // 光标落在括号中间

    typeChar(editor, QStringLiteral("q"));
    typeChar(editor, QStringLiteral(")")); // 输入已有的右括号只越过
    CHECK(editor->toPlainText() == QStringLiteral("(q)"));

    // 选中文本时用括号包裹
    editor->setPlainText(QStringLiteral("abc"));
    cursor = editor->textCursor();
    cursor.setPosition(0);
    cursor.setPosition(3, QTextCursor::KeepAnchor);
    editor->setTextCursor(cursor);
    typeChar(editor, QStringLiteral("["));
    CHECK(editor->toPlainText() == QStringLiteral("[abc]"));

    // --- 查找与替换 ---
    editor->setPlainText(QStringLiteral("alpha beta alpha"));
    CHECK(editor->findController()->matchesCount(QStringLiteral("alpha"), false, false) == 2);
    CHECK(editor->findController()->matchesCount(QStringLiteral("ALPHA"), true, false) == 0);
    CHECK(editor->findController()->find(QStringLiteral("beta"), false, false, false));
    CHECK(editor->textCursor().selectedText() == QStringLiteral("beta"));
    CHECK(!editor->findController()->find(QStringLiteral("missing"), false, false, false));

    CHECK(editor->findController()->replaceAll(QStringLiteral("alpha"), QStringLiteral("gamma"), false, false) == 2);
    CHECK(editor->toPlainText() == QStringLiteral("gamma beta gamma"));

    // 全词模式：单词内部的子串不计命中，手选子串也不直接替换。
    editor->setPlainText(QStringLiteral("alphabeta alpha"));
    CHECK(editor->findController()->replaceAll(QStringLiteral("alpha"), QStringLiteral("X"), false, true) == 1);
    CHECK(editor->toPlainText() == QStringLiteral("alphabeta X"));
    editor->setPlainText(QStringLiteral("alphabeta alpha"));
    QTextCursor substring = editor->textCursor();
    substring.setPosition(0);
    substring.setPosition(5, QTextCursor::KeepAnchor); // 选中 "alphabeta" 里的 "alpha"
    editor->setTextCursor(substring);
    CHECK(editor->findController()->replace(QStringLiteral("alpha"), QStringLiteral("X"), false, true));
    CHECK(editor->toPlainText() == QStringLiteral("alphabeta X"));

    // --- 只读页不参与编辑辅助 ---
    ResourceRef missing;
    missing.uri = dir.filePath(QStringLiteral("not-there.cpp"));
    missing.mime = QStringLiteral("text/x-c++src");
    auto *readonly = new TextFileEditor(missing);
    readonly->resize(480, 320);
    CHECK(!readonly->load()); // 文件不存在 -> 展示不可用并转只读
    CHECK(readonly->isReadOnly());
    readonly->setFocus();
    const QString beforeText = readonly->toPlainText();
    QTest::keyClick(readonly, Qt::Key_Tab);
    CHECK(readonly->toPlainText() == beforeText);

    // --- 主题切换刷新 token 色：构造时取一次不再有效 ---
    FakeThemeService theme;
    ResourceRef themed = ref;
    themed.uri = dir.filePath(QStringLiteral("themed.cpp"));
    CHECK(writeFile(themed.uri, QStringLiteral("int value = 1;\n")));
    auto *themedEditor = new TextFileEditor(themed, nullptr, &theme);
    themedEditor->resize(480, 320);
    CHECK(themedEditor->load());
    auto keywordColor = [themedEditor]() {
        const auto formats = themedEditor->document()->findBlockByNumber(0).layout()->formats();
        return formats.isEmpty() ? QColor() : formats.first().format.foreground().color();
    };
    CHECK(keywordColor() == QColor(QStringLiteral("#0000ff"))); // light 主题的 keyword 色
    theme.setTheme(QStringLiteral("dark"));
    CHECK(keywordColor() == QColor(QStringLiteral("#569cd6"))); // 订阅生效后重刷为 dark 的 keyword 色
    delete themedEditor;

    delete readonly;
    delete editor;
    return 0;
}
