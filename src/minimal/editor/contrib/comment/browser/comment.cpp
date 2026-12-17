#include "editor/contrib/comment/browser/comment.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

CommentTokens languageCommentTokens(const QString &languageId)
{
    // 载体差异表（头注 1）：本仓 lexer 语言 id → 注释符。对位基准各语言
    // language-configuration（cpp/javascript/typescript/rust/go/lua/python/ruby 等）。
    CommentTokens tokens;
    if (languageId == QLatin1String("cpp") || languageId == QLatin1String("c") ||
        languageId == QLatin1String("javascript") || languageId == QLatin1String("typescript") ||
        languageId == QLatin1String("java") || languageId == QLatin1String("rust") ||
        languageId == QLatin1String("go") || languageId == QLatin1String("jsonc") ||
        languageId == QLatin1String("scss") || languageId == QLatin1String("less"))
    {
        tokens.lineCommentTokens = {QStringLiteral("//")};
        tokens.blockCommentStart = QStringLiteral("/*");
        tokens.blockCommentEnd = QStringLiteral("*/");
    }
    else if (languageId == QLatin1String("python") || languageId == QLatin1String("ruby") ||
             languageId == QLatin1String("sh") || languageId == QLatin1String("yaml"))
    {
        tokens.lineCommentTokens = {QStringLiteral("#")};
    }
    else if (languageId == QLatin1String("lua"))
    {
        tokens.lineCommentTokens = {QStringLiteral("--")};
        tokens.blockCommentStart = QStringLiteral("--[[");
        tokens.blockCommentEnd = QStringLiteral("]]");
    }
    else if (languageId == QLatin1String("html") || languageId == QLatin1String("xml"))
    {
        tokens.blockCommentStart = QStringLiteral("<!--");
        tokens.blockCommentEnd = QStringLiteral("-->");
    }
    return tokens;
}

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 lineCommentCommand.ts 的行注释算法（Type :19 = Toggle(0)/Indent(1)/Remove(2)）。
enum class CommentType
{
    Toggle,
    Add,
    Remove
};

// 行首第一个非空白字符的字节位置（对位 :204 firstNonWhitespaceIndex 承载）。
int firstNonWhitespacePos(ScintillaEditorWidget *editor, int line1)
{
    const int s = scintillaEdit::lineStartPos(editor, line1);
    const int e = scintillaEdit::lineEndPos(editor, line1);
    const QByteArray text = scintillaEdit::rangeText(editor, s, e);
    int i = 0;
    while (i < text.size() && (text.at(i) == ' ' || text.at(i) == '\t'))
        ++i;
    return s + i;
}

// CommentLineAction（comment.ts:20）：对选区行逐行增/删/切行注释。
class CommentLineAction : public EditorAction
{
public:
    CommentLineAction(CommentType type, const QString &id, const QString &label)
        : EditorAction({id, label}), m_type(type)
    {
    }
    static QVariant exec(ScintillaEditorWidget *editor, CommentType type)
    {
        const CommentTokens tokens = languageCommentTokens(editor->languageId());
        if (tokens.lineCommentTokens.isEmpty())
            return QVariant(); // 无注释符语言静默（基准 :27 无模型同款静默）
        const QString token = tokens.lineCommentTokens.first();

        int startLine1 = 0;
        int endLine1 = 0;
        {
            int s = 0;
            int e = 0;
            scintillaEdit::selectionRange(editor, s, e);
            startLine1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, s)) + 1;
            endLine1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, e)) + 1;
            // 基准 :56-66：选区起止同列且无内容跨越 → 仅光标行（LineCommentCommand :64）。
        }

        editor->send(SCI_BEGINUNDOACTION);
        // 预判：行注释 Toggle 语义 = 全部已注释则移除，否则添加（基准 :91-100 的
        // shouldRemoveComments 判定）。
        bool allCommented = type == CommentType::Toggle;
        if (type == CommentType::Toggle)
        {
            for (int line = startLine1; line <= endLine1; ++line)
            {
                const int pos = firstNonWhitespacePos(editor, line);
                const QByteArray text = scintillaEdit::rangeText(editor, pos, pos + token.size());
                if (QString::fromUtf8(text) != token)
                {
                    allCommented = false;
                    break;
                }
            }
        }
        for (int line = startLine1; line <= endLine1; ++line)
        {
            const int pos = firstNonWhitespacePos(editor, line);
            const QByteArray text = scintillaEdit::rangeText(editor, pos, pos + token.size());
            const bool has = QString::fromUtf8(text) == token;
            if (type == CommentType::Add || (type == CommentType::Toggle && !allCommented))
            {
                if (!has)
                {
                    // 对位 lineCommentCommand :146（insertSpace=true 默认）：token + ' '。
                    scintillaEdit::replaceRange(editor, pos, pos, token.toUtf8() + QByteArray(" "));
                }
            }
            else if (type == CommentType::Remove || (type == CommentType::Toggle && allCommented))
            {
                if (has)
                {
                    int end = pos + token.size();
                    // insertSpace=true：顺带吞一个空格（基准 :209-216 的 _shouldIgnoreEmptyLine
                    // / space 吞并逻辑）。
                    const QByteArray after = scintillaEdit::rangeText(editor, end, end + 1);
                    if (after == " ")
                        end += 1;
                    scintillaEdit::replaceRange(editor, pos, end, QByteArray());
                }
            }
        }
        editor->send(SCI_ENDUNDOACTION);
        return QVariant();
    }

    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        return exec(editor, m_type);
    }

private:
    CommentType m_type;
};

// BlockCommentAction（comment.ts:135）+ BlockCommentCommand（blockCommentCommand.ts:20）。
class BlockCommentAction final : public EditorAction
{
public:
    BlockCommentAction()
        : EditorAction({QStringLiteral("editor.action.blockComment"), QStringLiteral("Toggle Block Comment")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        const CommentTokens tokens = languageCommentTokens(editor->languageId());
        if (tokens.blockCommentStart.isEmpty() || tokens.blockCommentEnd.isEmpty())
            return QVariant();
        const QByteArray open = tokens.blockCommentStart.toUtf8();
        const QByteArray close = tokens.blockCommentEnd.toUtf8();

        int s = 0;
        int e = 0;
        scintillaEdit::selectionRange(editor, s, e);

        // 对位 BlockCommentCommand :99-157：选区两侧已有块注释符 → 删除（toggle off），
        // 否则包裹（insertSpace=true 默认，基准 :38-58 包裹时加空格）。
        const QByteArray before = scintillaEdit::rangeText(editor, s - open.size(), s);
        const QByteArray after = scintillaEdit::rangeText(editor, e, e + close.size());
        if (before == open && after == close)
        {
            scintillaEdit::replaceRange(editor, e, e + close.size(), QByteArray());
            scintillaEdit::replaceRange(editor, s - open.size(), s, QByteArray());
        }
        else if (s != e)
        {
            const QByteArray text = scintillaEdit::rangeText(editor, s, e);
            const QByteArray inner = open + " " + text + " " + close;
            const int caret = scintillaEdit::replaceRange(editor, s, e, inner);
            editor->send(SCI_SETSEL, caret, caret);
        }
        else
        {
            // 无选区（基准 :160-178）：插入空块注释，光标落中间。
            const QByteArray text = open + " " + close;
            const int caret = scintillaEdit::replaceRange(editor, s, s, text);
            editor->send(SCI_SETSEL, caret - close.size(), caret - close.size());
        }
        return QVariant();
    }
};

// ---- 注册器（对位 comment.ts:178-181）----
struct CommentRegistrar
{
    CommentRegistrar()
    {
        static CommentLineAction toggle(CommentType::Toggle, QStringLiteral("editor.action.commentLine"),
                                        QStringLiteral("Toggle Line Comment"));
        static CommentLineAction add(CommentType::Add, QStringLiteral("editor.action.addCommentLine"),
                                     QStringLiteral("Add Line Comment"));
        static CommentLineAction remove(CommentType::Remove, QStringLiteral("editor.action.removeCommentLine"),
                                        QStringLiteral("Remove Line Comment"));
        static BlockCommentAction blockComment;
        registerEditorAction(&toggle);
        registerEditorAction(&add);
        registerEditorAction(&remove);
        registerEditorAction(&blockComment);
    }
};

const CommentRegistrar s_commentRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

// ---- comment.ts 三个具名 Action + 公共执行入口 ----

QVariant runLineComment(scintillaeditor::ScintillaEditorWidget *editor, int type)
{
    // 映射 h 的 int type（0/1/2）→ 实现内部 CommentType。
    CommentType ct = CommentType::Toggle;
    switch (type)
    {
        case 1: ct = CommentType::Add; break;
        case 2: ct = CommentType::Remove; break;
        default: ct = CommentType::Toggle; break;
    }
    return CommentLineAction::exec(editor, ct);
}

ToggleCommentLineAction::ToggleCommentLineAction()
    : EditorAction({QStringLiteral("editor.action.commentLine"), QStringLiteral("Toggle Line Comment")})
{
}
QVariant ToggleCommentLineAction::run(const instantiation::ServicesAccessor &,
                                      scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &)
{
    return runLineComment(editor, 0);
}

AddLineCommentAction::AddLineCommentAction()
    : EditorAction({QStringLiteral("editor.action.addCommentLine"), QStringLiteral("Add Line Comment")})
{
}
QVariant AddLineCommentAction::run(const instantiation::ServicesAccessor &,
                                   scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &)
{
    return runLineComment(editor, 1);
}

RemoveLineCommentAction::RemoveLineCommentAction()
    : EditorAction({QStringLiteral("editor.action.removeCommentLine"), QStringLiteral("Remove Line Comment")})
{
}
QVariant RemoveLineCommentAction::run(const instantiation::ServicesAccessor &,
                                      scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &)
{
    return runLineComment(editor, 2);
}

} // namespace nextpilot::plotscope::editor
