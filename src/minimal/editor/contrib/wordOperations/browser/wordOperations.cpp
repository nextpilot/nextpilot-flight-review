#include "editor/contrib/wordOperations/browser/wordOperations.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 MoveWordCommand（wordOperations.ts:33）的 Scintilla 词移动承载。
struct WordMoveSpec
{
    int message = 0; // SCI 词移动/扩展消息（含 EXTEND 变体，显式指定）
};

WordMoveSpec specFor(const QString &id)
{
    WordMoveSpec spec;
    if (id == QLatin1String("cursorWordStartLeft"))
        spec.message = SCI_WORDLEFT;
    else if (id == QLatin1String("cursorWordEndLeft"))
        spec.message = SCI_WORDLEFTEND;
    else if (id == QLatin1String("cursorWordLeft"))
        spec.message = SCI_WORDLEFT;
    else if (id == QLatin1String("cursorWordStartLeftSelect"))
        spec.message = SCI_WORDLEFTEXTEND;
    else if (id == QLatin1String("cursorWordEndLeftSelect"))
        spec.message = SCI_WORDLEFTENDEXTEND;
    else if (id == QLatin1String("cursorWordLeftSelect"))
        spec.message = SCI_WORDLEFTEXTEND;
    else if (id == QLatin1String("cursorWordStartRight"))
        spec.message = SCI_WORDRIGHT;
    else if (id == QLatin1String("cursorWordEndRight"))
        spec.message = SCI_WORDRIGHTEND;
    else if (id == QLatin1String("cursorWordRight"))
        spec.message = SCI_WORDRIGHT;
    else if (id == QLatin1String("cursorWordStartRightSelect"))
        spec.message = SCI_WORDRIGHTEXTEND;
    else if (id == QLatin1String("cursorWordEndRightSelect"))
        spec.message = SCI_WORDRIGHTENDEXTEND;
    else if (id == QLatin1String("cursorWordRightSelect"))
        spec.message = SCI_WORDRIGHTEXTEND;
    return spec; // accessibility 变体与对应普通变体同义（头注 3），在注册器统一映射
}

class WordMoveCommand final : public EditorCommand
{
public:
    WordMoveCommand(const QString &id, const QString &label)
        : EditorCommand(ICommandOptions{id, nullptr, QVariantMap(), {}}), m_label(label)
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        editor->send(specFor(id).message);
        return QVariant();
    }

private:
    QString m_label;
};

// 对位 DeleteWordCommand（:323）与 DeleteInsideWord（:470）。
class DeleteWordCommand final : public EditorCommand
{
public:
    enum Mode
    {
        StartLeft, // 'deleteWordStartLeft'：删到词首（左）
        EndLeft,   // 'deleteWordEndLeft'：删到词尾（左）
        WordLeft,  // 'deleteWordLeft'：词分类删除（左）
        StartRight,
        EndRight,
        WordRight
    };
    DeleteWordCommand(Mode mode) : EditorCommand(ICommandOptions{idFor(mode), nullptr, QVariantMap(), {}}), m_mode(mode)
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        int from = caret;
        int to = caret;
        switch (m_mode)
        {
            case StartLeft: from = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false)); break;
            case EndLeft:
                from = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
                if (from > caret)
                    from = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
                break;
            case WordLeft: editor->send(SCI_DELWORDLEFT); return QVariant();
            case StartRight: to = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false)); break;
            case EndRight:
                to = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
                if (to < caret)
                    to = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
                break;
            case WordRight: editor->send(SCI_DELWORDRIGHT); return QVariant();
        }
        scintillaEdit::replaceRange(editor, qMin(from, to), qMax(from, to), QByteArray());
        return QVariant();
    }

private:
    static QString idFor(Mode mode)
    {
        switch (mode)
        {
            case StartLeft: return QStringLiteral("deleteWordStartLeft");
            case EndLeft: return QStringLiteral("deleteWordEndLeft");
            case WordLeft: return QStringLiteral("deleteWordLeft");
            case StartRight: return QStringLiteral("deleteWordStartRight");
            case EndRight: return QStringLiteral("deleteWordEndRight");
            case WordRight: return QStringLiteral("deleteWordRight");
        }
        return QString();
    }
    Mode m_mode;
};

// DeleteInsideWord（wordOperations.ts:470）：删除光标所在词内部（词首至词尾）。
class DeleteInsideWord final : public EditorAction
{
public:
    DeleteInsideWord() : EditorAction({QStringLiteral("deleteInsideWord"), QStringLiteral("Delete Word")}) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :485-537：词内区间 = 左词首（忽略光标贴词首的边界分类）至右词尾。
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        int s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
        int e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
        if (s == e)
            return QVariant(); // 基准 :510：不在词中无操作
        const int caret2 = scintillaEdit::replaceRange(editor, s, e, QByteArray());
        editor->send(SCI_SETSEL, caret2, caret2);
        return QVariant();
    }
};

// ---- 注册器（对位 wordOperations.ts:518-540）----
struct WordOperationsRegistrar
{
    WordOperationsRegistrar()
    {
        // cursor 命令族（19 id；accessibility 变体与普通变体同义承载——头注 3）：
        static WordMoveCommand cursorWordStartLeft(QStringLiteral("cursorWordStartLeft"),
                                                   QStringLiteral("Cursor Word Start Left"));
        static WordMoveCommand cursorWordEndLeft(QStringLiteral("cursorWordEndLeft"),
                                                 QStringLiteral("Cursor Word End Left"));
        static WordMoveCommand cursorWordLeft(QStringLiteral("cursorWordLeft"), QStringLiteral("Cursor Word Left"));
        static WordMoveCommand cursorWordStartLeftSelect(QStringLiteral("cursorWordStartLeftSelect"),
                                                         QStringLiteral("Cursor Word Start Left Select"));
        static WordMoveCommand cursorWordEndLeftSelect(QStringLiteral("cursorWordEndLeftSelect"),
                                                       QStringLiteral("Cursor Word End Left Select"));
        static WordMoveCommand cursorWordLeftSelect(QStringLiteral("cursorWordLeftSelect"),
                                                    QStringLiteral("Cursor Word Left Select"));
        static WordMoveCommand cursorWordAccessibilityLeft(QStringLiteral("cursorWordAccessibilityLeft"),
                                                           QStringLiteral("Cursor Word Accessibility Left"));
        static WordMoveCommand cursorWordAccessibilityLeftSelect(
            QStringLiteral("cursorWordAccessibilityLeftSelect"),
            QStringLiteral("Cursor Word Accessibility Left Select"));
        static WordMoveCommand cursorWordStartRight(QStringLiteral("cursorWordStartRight"),
                                                    QStringLiteral("Cursor Word Start Right"));
        static WordMoveCommand cursorWordEndRight(QStringLiteral("cursorWordEndRight"),
                                                  QStringLiteral("Cursor Word End Right"));
        static WordMoveCommand cursorWordRight(QStringLiteral("cursorWordRight"), QStringLiteral("Cursor Word Right"));
        static WordMoveCommand cursorWordStartRightSelect(QStringLiteral("cursorWordStartRightSelect"),
                                                          QStringLiteral("Cursor Word Start Right Select"));
        static WordMoveCommand cursorWordEndRightSelect(QStringLiteral("cursorWordEndRightSelect"),
                                                        QStringLiteral("Cursor Word End Right Select"));
        static WordMoveCommand cursorWordRightSelect(QStringLiteral("cursorWordRightSelect"),
                                                     QStringLiteral("Cursor Word Right Select"));
        static WordMoveCommand cursorWordAccessibilityRight(QStringLiteral("cursorWordAccessibilityRight"),
                                                            QStringLiteral("Cursor Word Accessibility Right"));
        static WordMoveCommand cursorWordAccessibilityRightSelect(
            QStringLiteral("cursorWordAccessibilityRightSelect"),
            QStringLiteral("Cursor Word Accessibility Right Select"));

        static DeleteWordCommand deleteWordStartLeft(DeleteWordCommand::StartLeft);
        static DeleteWordCommand deleteWordEndLeft(DeleteWordCommand::EndLeft);
        static DeleteWordCommand deleteWordLeft(DeleteWordCommand::WordLeft);
        static DeleteWordCommand deleteWordStartRight(DeleteWordCommand::StartRight);
        static DeleteWordCommand deleteWordEndRight(DeleteWordCommand::EndRight);
        static DeleteWordCommand deleteWordRight(DeleteWordCommand::WordRight);

        static DeleteInsideWord deleteInsideWord;

        registerEditorCommand(&cursorWordStartLeft);
        registerEditorCommand(&cursorWordEndLeft);
        registerEditorCommand(&cursorWordLeft);
        registerEditorCommand(&cursorWordStartLeftSelect);
        registerEditorCommand(&cursorWordEndLeftSelect);
        registerEditorCommand(&cursorWordLeftSelect);
        registerEditorCommand(&cursorWordAccessibilityLeft);
        registerEditorCommand(&cursorWordAccessibilityLeftSelect);
        registerEditorCommand(&cursorWordStartRight);
        registerEditorCommand(&cursorWordEndRight);
        registerEditorCommand(&cursorWordRight);
        registerEditorCommand(&cursorWordStartRightSelect);
        registerEditorCommand(&cursorWordEndRightSelect);
        registerEditorCommand(&cursorWordRightSelect);
        registerEditorCommand(&cursorWordAccessibilityRight);
        registerEditorCommand(&cursorWordAccessibilityRightSelect);
        registerEditorCommand(&deleteWordStartLeft);
        registerEditorCommand(&deleteWordEndLeft);
        registerEditorCommand(&deleteWordLeft);
        registerEditorCommand(&deleteWordStartRight);
        registerEditorCommand(&deleteWordEndRight);
        registerEditorCommand(&deleteWordRight);
        registerEditorAction(&deleteInsideWord);
    }
};

const WordOperationsRegistrar s_wordOperationsRegistrar;

} // namespace

} // namespace nextpilot::plotscope::editor
