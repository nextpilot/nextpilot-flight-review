#pragma once

// linesOperations.h —— 对位 VSCode `editor/contrib/linesOperations/browser/linesOperations.ts`
// （1.148.0，1416 行）：行操作 EditorAction 命令面。
//
// 基准具名契约（一比一，含继承链）：
//   AbstractCopyLinesAction(:33) → CopyLinesUpAction(:78)/CopyLinesDownAction(:101)
//   DuplicateSelectionAction(:124)
//   AbstractMoveLinesAction(:167) → MoveLinesUpAction(:193)/MoveLinesDownAction(:216)
//   AbstractSortLinesAction(:239) → SortLinesAscendingAction(:276)/SortLinesDescendingAction(:287)
//   DeleteDuplicateLinesAction(:298)/ReverseLinesAction(:374)
//   TrimTrailingWhitespaceArgs(:450)/TrimTrailingWhitespaceAction(:454)
//   IDeleteLinesOperation(:500)/DeleteLinesAction(:507)
//   IndentLinesAction(:611)/OutdentLinesAction(:637)
//   InsertLineBeforeAction(:657)/InsertLineAfterAction(:683)
//   AbstractDeleteAllToBoundaryAction(:709) → DeleteAllLeftAction(:752)/DeleteAllRightAction(:830)
//   JoinLinesAction(:897)/TransposeAction(:1057)
//   AbstractCaseAction(:1115) → Upper/Lower(:1171)/Title(:1216)/Snake(:1241)/Camel(:1270)/
//     Pascal(:1298)/Kebab(:1336) CaseAction；BackwardsCompatibleRegExp(:1186)。
//
// 载体差异（登记）：
//   1. 基准经 executeCommands/MoveLinesCommand/SortLinesCommand 等模型编辑接口；本仓走
//      ScintillaEditUtil（SCI 目标范围读写）。
//   2. moveLines autoIndent 语义 → SCI_MOVESELECTEDLINESUP/DOWN + 邻行缩进回填。
//   3. 多光标 → 单区间。
//   4. BackwardsCompatibleRegExp → QRegularExpression（Qt 内置正则；isSupported 恒真）。
//   5. kbOpts/menuOpts 呈现面不落 editor 层。

#include <QByteArray>
#include <QCollator>
#include <QRegularExpression>
#include <QString>
#include <optional>

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 SortLinesCommand.getCollator（sortLinesCommand.ts:14）：区域感知排序器。
QCollator sortLinesCollator();

// 对位 abstract AbstractCopyLinesAction（:33 extends EditorAction）。
class AbstractCopyLinesAction : public EditorAction
{
public:
    explicit AbstractCopyLinesAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    bool m_down; // :34 down
};

// 对位 CopyLinesUpAction（:78 extends AbstractCopyLinesAction，'editor.action.copyLinesUpAction'）。
class CopyLinesUpAction : public AbstractCopyLinesAction
{
public:
    CopyLinesUpAction();
};

// 对位 CopyLinesDownAction（:101 extends AbstractCopyLinesAction，'editor.action.copyLinesDownAction'）。
class CopyLinesDownAction : public AbstractCopyLinesAction
{
public:
    CopyLinesDownAction();
};

// 对位 DuplicateSelectionAction（:124 extends EditorAction，'editor.action.duplicateSelection'）。
class DuplicateSelectionAction : public EditorAction
{
public:
    DuplicateSelectionAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 abstract AbstractMoveLinesAction（:167 extends EditorAction）。
class AbstractMoveLinesAction : public EditorAction
{
public:
    explicit AbstractMoveLinesAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    // 对位 moveLinesCommand autoIndent：按目标邻行缩进重排（载体差异 2）。
    static void reindentMovedLines(scintillaeditor::ScintillaEditorWidget *editor, int selStartLine, int selEndLine,
                                   bool up);
    bool m_up;
};

// 对位 MoveLinesUpAction（:193 extends AbstractMoveLinesAction，'editor.action.moveLinesUpAction'）。
class MoveLinesUpAction : public AbstractMoveLinesAction
{
public:
    MoveLinesUpAction();
};

// 对位 MoveLinesDownAction（:216 extends AbstractMoveLinesAction，'editor.action.moveLinesDownAction'）。
class MoveLinesDownAction : public AbstractMoveLinesAction
{
public:
    MoveLinesDownAction();
};

// 对位 abstract AbstractSortLinesAction（:239 extends EditorAction）。
class AbstractSortLinesAction : public EditorAction
{
public:
    explicit AbstractSortLinesAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    bool m_descending;
};

// 对位 SortLinesAscendingAction（:276 extends AbstractSortLinesAction）。
class SortLinesAscendingAction : public AbstractSortLinesAction
{
public:
    SortLinesAscendingAction();
};

// 对位 SortLinesDescendingAction（:287 extends AbstractSortLinesAction）。
class SortLinesDescendingAction : public AbstractSortLinesAction
{
public:
    SortLinesDescendingAction();
};

// 对位 DeleteDuplicateLinesAction（:298 extends EditorAction，'editor.action.removeDuplicateLines'）。
class DeleteDuplicateLinesAction : public EditorAction
{
public:
    DeleteDuplicateLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 ReverseLinesAction（:374 extends EditorAction，'editor.action.reverseLines'）。
class ReverseLinesAction : public EditorAction
{
public:
    ReverseLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 TrimTrailingWhitespaceArgs（:450）：args.reason 可取值 'auto-save'。
struct TrimTrailingWhitespaceArgs
{
    QString reason; // 空 = 未传；'auto-save'
};

// 对位 TrimTrailingWhitespaceAction（:454 extends EditorAction）。
class TrimTrailingWhitespaceAction : public EditorAction
{
public:
    TrimTrailingWhitespaceAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 IDeleteLinesOperation（:500）：删行操作的区间/列形状。
struct IDeleteLinesOperation
{
    int startLineNumber = 0;      // :501
    int selectionStartColumn = 0; // :502
    int endLineNumber = 0;        // :503
    int positionColumn = 0;       // :504
};

// 对位 DeleteLinesAction（:507 extends EditorAction，'editor.action.deleteLines'）。
class DeleteLinesAction : public EditorAction
{
public:
    DeleteLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 IndentLinesAction（:611 extends EditorAction，'editor.action.indentLines'）。
class IndentLinesAction : public EditorAction
{
public:
    IndentLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 OutdentLinesAction（:637 extends EditorAction，'editor.action.outdentLines'）。
class OutdentLinesAction : public EditorAction
{
public:
    OutdentLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertLineBeforeAction（:657 extends EditorAction，'editor.action.insertLineBefore'）。
class InsertLineBeforeAction : public EditorAction
{
public:
    InsertLineBeforeAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertLineAfterAction（:683 extends EditorAction，'editor.action.insertLineAfter'）。
class InsertLineAfterAction : public EditorAction
{
public:
    InsertLineAfterAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 abstract AbstractDeleteAllToBoundaryAction（:709 extends EditorAction）。
class AbstractDeleteAllToBoundaryAction : public EditorAction
{
public:
    explicit AbstractDeleteAllToBoundaryAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    // 对位 _getRangesToDelete/_getEndCursorState 的方向语义：Scintilla 载体以方向位承载。
    bool m_left;
};

// 对位 DeleteAllLeftAction（:752 extends AbstractDeleteAllToBoundaryAction，'deleteAllLeft'）。
class DeleteAllLeftAction : public AbstractDeleteAllToBoundaryAction
{
public:
    DeleteAllLeftAction();
};

// 对位 DeleteAllRightAction（:830 extends AbstractDeleteAllToBoundaryAction，'deleteAllRight'）。
class DeleteAllRightAction : public AbstractDeleteAllToBoundaryAction
{
public:
    DeleteAllRightAction();
};

// 对位 JoinLinesAction（:897 extends EditorAction，'editor.action.joinLines'）。
class JoinLinesAction : public EditorAction
{
public:
    JoinLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 TransposeAction（:1057 extends EditorAction，'editor.action.transpose'）。
class TransposeAction : public EditorAction
{
public:
    TransposeAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 BackwardsCompatibleRegExp（:1186）：延时构造的正则包装；get → nullptr 表示不支持。
class BackwardsCompatibleRegExp
{
public:
    BackwardsCompatibleRegExp(QString pattern, QString flags);
    const QRegularExpression *get() const; // :1202
    bool isSupported() const;              // :1210

private:
    mutable std::optional<QRegularExpression> m_actual; // :1187 _actual
    QString m_pattern;                                  // :1190 _pattern
    QString m_flags;                                    // :1191 _flags
};

// 对位 abstract AbstractCaseAction（:1115 extends EditorAction）：大小写转换族基类。
class AbstractCaseAction : public EditorAction
{
public:
    explicit AbstractCaseAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    // 对位 :1143 protected abstract _modifyText：子类给出文本转换。
    virtual QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const = 0;
};

// ---- 大小写转换动作（基准 :1156-1370，均 extends AbstractCaseAction）----

// UpperCaseAction（:1156，'editor.action.transformToUppercase'）
class UpperCaseAction : public AbstractCaseAction
{
public:
    UpperCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// LowerCaseAction（:1171，'editor.action.transformToLowercase'）
class LowerCaseAction : public AbstractCaseAction
{
public:
    LowerCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// TitleCaseAction（:1216，'editor.action.transformToTitlecase'）
class TitleCaseAction : public AbstractCaseAction
{
public:
    TitleCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// SnakeCaseAction（:1241，'editor.action.transformToSnakecase'）
class SnakeCaseAction : public AbstractCaseAction
{
public:
    SnakeCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// CamelCaseAction（:1270，'editor.action.transformToCamelcase'）
class CamelCaseAction : public AbstractCaseAction
{
public:
    CamelCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// PascalCaseAction（:1298，'editor.action.transformToPascalcase'）
class PascalCaseAction : public AbstractCaseAction
{
public:
    PascalCaseAction();

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;
};

// KebabCaseAction（:1336，'editor.action.transformToKebabcase'）
class KebabCaseAction : public AbstractCaseAction
{
public:
    KebabCaseAction();
    static bool isSupported(); // :1338

protected:
    QByteArray _modifyText(const QByteArray &text, const QByteArray &languageId) const override;

private:
    // 对位 :1349-1351 三个 static 正则。C++ 承载：function-local static 引用访问面，
    // 首次访问构造，规避静态初始化抛异常面（先例 9680053 / files.contribution.cpp）。
    static const BackwardsCompatibleRegExp &caseBoundary();       // :1349
    static const BackwardsCompatibleRegExp &singleLetters();      // :1350
    static const BackwardsCompatibleRegExp &underscoreBoundary(); // :1351
};

} // namespace nextpilot::plotscope::editor
