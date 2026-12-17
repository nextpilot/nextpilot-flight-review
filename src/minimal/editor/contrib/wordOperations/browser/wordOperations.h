#pragma once

// wordOperations.h —— 对位 VSCode `editor/contrib/wordOperations/browser/wordOperations.ts`
// （1.148.0，540 行）：词移动/词删除命令面。
//
// 基准具名契约（一比一，含继承链）：
//   MoveWordOptions(:28)/MoveWordCommand(:33)/WordLeftCommand(:89)/WordRightCommand(:95)、
//   16 个 cursor 命令（:101-316）、DeleteWordOptions(:318)/DeleteWordCommand(:323)/
//   DeleteWordLeftCommand(:370)/DeleteWordRightCommand(:379)、6 个 delete 命令（:392-464）、
//   DeleteInsideWord(:470 EditorAction）。注册面 :518-540。
//
// 载体差异（登记）：
//   1. 基准词移动走 WordOperations.moveWordLeft/Right（word 分类器 + wordNavigationType
//      + 多光标判据）；本仓以 Scintilla 词原语承载，wordNavigationType + inSelectionMode
//      → SCI_WORDLEFT/WORDLEFTEND/WORDRIGHT/WORDRIGHTEND（+ EXTEND 变体）。wordSeparators
//      自定义词界不承载（Scintilla 词表为固定语义）。
//   2. 基准 DeleteWordCommand 的"_delete(ctx, wordNavigationType) → Range"由本仓同名
//      protected _delete(editor) 承载：whitespaceHeuristics → SCI_DELWORD*，否则词位计算
//      + scintillaEdit::replaceRange（空白吞并边界按 Scintilla 词表）。
//   3. 多选区（基准全部命令）→ 单区间（头注同 linesOperations）。
//   4. kbOpts/键位数据面不承载（同各 contrib 单元）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 cursorWordOperations.ts:44 的 WordNavigationType（本仓具名类型落在此消费头；
// 基准家在 common/cursor/cursorWordOperations.ts，登记为 elsewhere 桥接债）。
enum class WordNavigationType : int
{
    WordStart = 0,
    WordStartFast = 1,
    WordEnd = 2,
    WordAccessibility = 3, // 对位 :48 Respect chrome definition of a word
};

// 对位 MoveWordOptions（wordOperations.ts:28 interface extends ICommandOptions）。
// precondition/kbOpts 数据面不承载（载体差异 4）。
struct MoveWordOptions
{
    QString id;                                                            // :105 id
    bool inSelectionMode = false;                                          // :29
    WordNavigationType wordNavigationType = WordNavigationType::WordStart; // :30
};

// 对位 abstract MoveWordCommand（:33 extends EditorCommand）。
class MoveWordCommand : public EditorCommand
{
public:
    explicit MoveWordCommand(const MoveWordOptions &opts);
    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                              scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &args) override;

protected:
    // 对位 :86 protected abstract _move：返回待发送的 Scintilla 词移动消息。
    virtual int _move() const = 0;
    bool m_inSelectionMode;                  // :35 _inSelectionMode
    WordNavigationType m_wordNavigationType; // :36 _wordNavigationType
};

// 对位 WordLeftCommand（:89 extends MoveWordCommand）：_move → 左向词消息。
class WordLeftCommand : public MoveWordCommand
{
public:
    using MoveWordCommand::MoveWordCommand;

protected:
    int _move() const override;
};

// 对位 WordRightCommand（:95 extends MoveWordCommand）：_move → 右向词消息。
class WordRightCommand : public MoveWordCommand
{
public:
    using MoveWordCommand::MoveWordCommand;

protected:
    int _move() const override;
};

// ---- 左向 cursor 命令（基准 :101-208）----
class CursorWordStartLeft : public WordLeftCommand
{
public:
    CursorWordStartLeft();
};
class CursorWordEndLeft : public WordLeftCommand
{
public:
    CursorWordEndLeft();
};
class CursorWordLeft : public WordLeftCommand
{
public:
    CursorWordLeft();
};
class CursorWordStartLeftSelect : public WordLeftCommand
{
public:
    CursorWordStartLeftSelect();
};
class CursorWordEndLeftSelect : public WordLeftCommand
{
public:
    CursorWordEndLeftSelect();
};
class CursorWordLeftSelect : public WordLeftCommand
{
public:
    CursorWordLeftSelect();
};
class CursorWordAccessibilityLeft : public WordLeftCommand
{
public:
    CursorWordAccessibilityLeft();
};
class CursorWordAccessibilityLeftSelect : public WordLeftCommand
{
public:
    CursorWordAccessibilityLeftSelect();
};

// ---- 右向 cursor 命令（基准 :210-316）----
class CursorWordStartRight : public WordRightCommand
{
public:
    CursorWordStartRight();
};
class CursorWordEndRight : public WordRightCommand
{
public:
    CursorWordEndRight();
};
class CursorWordRight : public WordRightCommand
{
public:
    CursorWordRight();
};
class CursorWordStartRightSelect : public WordRightCommand
{
public:
    CursorWordStartRightSelect();
};
class CursorWordEndRightSelect : public WordRightCommand
{
public:
    CursorWordEndRightSelect();
};
class CursorWordRightSelect : public WordRightCommand
{
public:
    CursorWordRightSelect();
};
class CursorWordAccessibilityRight : public WordRightCommand
{
public:
    CursorWordAccessibilityRight();
};
class CursorWordAccessibilityRightSelect : public WordRightCommand
{
public:
    CursorWordAccessibilityRightSelect();
};

// 对位 DeleteWordOptions（wordOperations.ts:318 interface extends ICommandOptions）。
struct DeleteWordOptions
{
    QString id;                                                            // :399 id
    bool whitespaceHeuristics = false;                                     // :319
    WordNavigationType wordNavigationType = WordNavigationType::WordStart; // :320
};

// 对位 abstract DeleteWordCommand（:323 extends EditorCommand）。
class DeleteWordCommand : public EditorCommand
{
public:
    explicit DeleteWordCommand(const DeleteWordOptions &opts);
    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                              scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &args) override;

protected:
    // 对位 :367 protected abstract _delete：本仓直接执行删除（载体差异 2）。
    virtual void _delete(scintillaeditor::ScintillaEditorWidget *editor) const = 0;
    bool m_whitespaceHeuristics;             // :324 _whitespaceHeuristics
    WordNavigationType m_wordNavigationType; // :325 _wordNavigationType
};

// 对位 DeleteWordLeftCommand（:370 extends DeleteWordCommand）。
class DeleteWordLeftCommand : public DeleteWordCommand
{
public:
    using DeleteWordCommand::DeleteWordCommand;

protected:
    void _delete(scintillaeditor::ScintillaEditorWidget *editor) const override;
};

// 对位 DeleteWordRightCommand（:379 extends DeleteWordCommand）。
class DeleteWordRightCommand : public DeleteWordCommand
{
public:
    using DeleteWordCommand::DeleteWordCommand;

protected:
    void _delete(scintillaeditor::ScintillaEditorWidget *editor) const override;
};

// ---- delete 命令（基准 :392-464）----
class DeleteWordStartLeft : public DeleteWordLeftCommand
{
public:
    DeleteWordStartLeft();
};
class DeleteWordEndLeft : public DeleteWordLeftCommand
{
public:
    DeleteWordEndLeft();
};
class DeleteWordLeft : public DeleteWordLeftCommand
{
public:
    DeleteWordLeft();
};
class DeleteWordStartRight : public DeleteWordRightCommand
{
public:
    DeleteWordStartRight();
};
class DeleteWordEndRight : public DeleteWordRightCommand
{
public:
    DeleteWordEndRight();
};
class DeleteWordRight : public DeleteWordRightCommand
{
public:
    DeleteWordRight();
};

// 对位 DeleteInsideWord（:470 extends EditorAction）。
class DeleteInsideWord : public EditorAction
{
public:
    DeleteInsideWord();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

} // namespace nextpilot::plotscope::editor
