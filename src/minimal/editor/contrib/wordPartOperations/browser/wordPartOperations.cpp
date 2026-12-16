#include "editor/contrib/wordPartOperations/browser/wordPartOperations.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 WordPartLeftCommand（wordPartOperations.ts:70 extends MoveWordCommand）：
// 光标向左子词段移动，inSelectionMode 决定是否 EXTEND。
class WordPartLeftCommand : public EditorCommand
{
public:
    explicit WordPartLeftCommand(const QString &id, bool extend = false)
        : EditorCommand(ICommandOptions{id, nullptr, QVariantMap(), {}}), m_extend(extend)
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        editor->send(m_extend ? SCI_WORDPARTLEFTEXTEND : SCI_WORDPARTLEFT); // 载体差异 1：SCI_WORDPART* 承载
        return QVariant();
    }

private:
    bool m_extend;
};

// 对位 WordPartRightCommand（wordPartOperations.ts:113 extends MoveWordCommand）。
class WordPartRightCommand : public EditorCommand
{
public:
    explicit WordPartRightCommand(const QString &id, bool extend = false)
        : EditorCommand(ICommandOptions{id, nullptr, QVariantMap(), {}}), m_extend(extend)
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        editor->send(m_extend ? SCI_WORDPARTRIGHTEXTEND : SCI_WORDPARTRIGHT); // 载体差异 1：SCI_WORDPART* 承载
        return QVariant();
    }

private:
    bool m_extend;
};

// 对位 DeleteWordPartLeft（wordPartOperations.ts:18 extends DeleteWordCommand）。
class DeleteWordPartLeft final : public EditorCommand
{
public:
    DeleteWordPartLeft()
        : EditorCommand(ICommandOptions{QStringLiteral("deleteWordPartLeft"), nullptr, QVariantMap(), {}})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        // 载体差异 2：_delete 回退路径（基准 :28-31 删无可删时落文首/文尾）在 Scintilla
        // 词原语下天然为无操作，不另行承载。SCI_WORDPART* 为光标移动命令（非查询），
        // 词位经"移动-读取-回设"两步承载。
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        editor->send(SCI_WORDPARTLEFT);
        const int from = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        if (from >= caret)
            return QVariant();
        scintillaEdit::replaceRange(editor, from, caret, QByteArray());
        editor->send(SCI_SETSEL, from, from);
        return QVariant();
    }
};

// 对位 DeleteWordPartRight（wordPartOperations.ts:43 extends DeleteWordCommand）。
class DeleteWordPartRight final : public EditorCommand
{
public:
    DeleteWordPartRight()
        : EditorCommand(ICommandOptions{QStringLiteral("deleteWordPartRight"), nullptr, QVariantMap(), {}})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        // 载体差异 2：_delete 回退路径（基准 :58-61 删无可删时落文尾）在 Scintilla 词原语下
        // 天然为无操作，不另行承载；词位经"移动-读取-回设"两步承载。
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        editor->send(SCI_WORDPARTRIGHT);
        const int to = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        if (to <= caret)
            return QVariant();
        scintillaEdit::replaceRange(editor, caret, to, QByteArray());
        editor->send(SCI_SETSEL, caret, caret);
        return QVariant();
    }
};

class WordPartOperationsRegistrar
{
public:
    WordPartOperationsRegistrar()
    {
        static WordPartLeftCommand partLeft(QStringLiteral("cursorWordPartLeft"));                      // :75
        static WordPartLeftCommand partLeftSelect(QStringLiteral("cursorWordPartLeftSelect"), true);    // :94
        static WordPartRightCommand partRight(QStringLiteral("cursorWordPartRight"));                   // :118
        static WordPartRightCommand partRightSelect(QStringLiteral("cursorWordPartRightSelect"), true); // :134
        // 载体差异 3：别名 'cursorWordPartStartLeft*'（基准 :92/:111 registerCommandAlias）→
        // 同一基准类双 id 注册，不另造类名。
        static WordPartLeftCommand partStartLeftAlias(QStringLiteral("cursorWordPartStartLeft"));
        static WordPartLeftCommand partStartLeftSelectAlias(QStringLiteral("cursorWordPartStartLeftSelect"), true);
        static DeleteWordPartLeft deleteLeft;
        static DeleteWordPartRight deleteRight;
        registerEditorCommand(&partLeft);
        registerEditorCommand(&partLeftSelect);
        registerEditorCommand(&partRight);
        registerEditorCommand(&partRightSelect);
        registerEditorCommand(&partStartLeftAlias);
        registerEditorCommand(&partStartLeftSelectAlias);
        registerEditorCommand(&deleteLeft);
        registerEditorCommand(&deleteRight);
    }
};

const WordPartOperationsRegistrar s_wordPartOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
