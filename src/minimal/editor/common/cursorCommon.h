#pragma once

// 对位 VSCode src/vs/editor/common/cursorCommon.ts 的 SelectionStartKind /
// SingleCursorState / CursorState / PartialCursorState / PartialModelCursorState /
// PartialViewCursorState。
// C++ 承载：PartialModelCursorState / PartialViewCursorState 的对偶「一个为空」用
// std::optional 表达（基准为 null 字段），PartialCursorState 即两者之并。
//   SelectionStartKind.Simple/Word/Line → SelectionStartKind::Simple/Word/Line（cursorCommon.ts:333）
//   SingleCursorState(selectionStart, selectionStartKind, selectionStartLeftoverVisibleColumns, position, leftoverVisibleColumns)（:347）
//   CursorState.fromModelState(modelState)（:274）
//   CursorState.fromViewState(viewState)（:278）

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"

#include <QMap>
#include <QString>
#include <QVariant>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor {

// 对位 SelectionStartKind（cursorCommon.ts:333）：选区起点是怎么起出来的。
enum class SelectionStartKind
{
    Simple,
    Word,
    Line
};

// 对位 SingleCursorState（cursorCommon.ts:342）：单个光标在 model 或 view 上的状态。
class SingleCursorState
{
public:
    SingleCursorState() = default;
    // 对位 new SingleCursorState(selectionStart, selectionStartKind, ..., position, leftoverVisibleColumns)。
    SingleCursorState(const core::Range &selectionStart, SelectionStartKind selectionStartKind,
                      int selectionStartLeftoverVisibleColumns, const core::Position &position,
                      int leftoverVisibleColumns)
        : selectionStart(selectionStart), selectionStartKind(selectionStartKind),
          selectionStartLeftoverVisibleColumns(selectionStartLeftoverVisibleColumns), position(position),
          leftoverVisibleColumns(leftoverVisibleColumns), selection(computeSelection(selectionStart, position))
    {
    }

    // 对位 equals(other)。
    bool equals(const SingleCursorState &other) const
    {
        return selectionStartLeftoverVisibleColumns == other.selectionStartLeftoverVisibleColumns &&
               leftoverVisibleColumns == other.leftoverVisibleColumns &&
               selectionStartKind == other.selectionStartKind && position.equals(other.position) &&
               selectionStart.equalsRange(other.selectionStart);
    }

    // 对位 hasSelection()。
    bool hasSelection() const { return !selection.isEmpty() || !selectionStart.isEmpty(); }

    // 对位 readonly selectionStart: Range。
    core::Range selectionStart;
    // 对位 readonly selectionStartKind: SelectionStartKind。
    SelectionStartKind selectionStartKind = SelectionStartKind::Simple;
    // 对位 readonly selectionStartLeftoverVisibleColumns: number。
    int selectionStartLeftoverVisibleColumns = 0;
    // 对位 readonly position: Position。
    core::Position position;
    // 对位 readonly leftoverVisibleColumns: number。
    int leftoverVisibleColumns = 0;
    // 对位 readonly selection: Selection（构造期由 selectionStart + position 算出）。
    core::Selection selection;

private:
    // 对位 _computeSelection(selectionStart, position)（cursorCommon.ts:393）。
    static core::Selection computeSelection(const core::Range &selectionStart, const core::Position &position)
    {
        if (selectionStart.isEmpty() || !position.isBeforeOrEqual(selectionStart.getStartPosition()))
            return core::Selection::selectionFromRange(
                core::Range::fromPositions(selectionStart.getStartPosition(), position));
        return core::Selection::selectionFromRange(
            core::Range::fromPositions(selectionStart.getEndPosition(), position));
    }
};

// 对位 PartialModelCursorState（cursorCommon.ts:313）：只有 modelState，viewState 为 null。
struct PartialModelCursorState
{
    SingleCursorState modelState;
};

// 对位 PartialViewCursorState（cursorCommon.ts:323）：只有 viewState，modelState 为 null。
struct PartialViewCursorState
{
    SingleCursorState viewState;
};

// 对位 PartialCursorState（cursorCommon.ts:269）：CursorState | PartialModelCursorState | PartialViewCursorState。
struct PartialCursorState
{
    std::optional<SingleCursorState> modelState;
    std::optional<SingleCursorState> viewState;
};

// 对位 CursorState（cursorCommon.ts:271）：model 侧与 view 侧各一份状态。
class CursorState
{
public:
    // 对位 CursorState.fromModelState(modelState): PartialModelCursorState（:274）。
    static PartialCursorState fromModelState(const SingleCursorState &modelState)
    {
        PartialCursorState state;
        state.modelState = modelState;
        return state;
    }
    // 对位 CursorState.fromViewState(viewState): PartialViewCursorState（:278）。
    static PartialCursorState fromViewState(const SingleCursorState &viewState)
    {
        PartialCursorState state;
        state.viewState = viewState;
        return state;
    }
    // 对位 CursorState.fromModelSelection(modelSelection): PartialModelCursorState（:282）。
    static PartialCursorState fromModelSelection(const core::Selection &modelSelection)
    {
        return fromModelState(SingleCursorState(
            core::Range::fromPositions(modelSelection.getSelectionStart(), modelSelection.getSelectionStart()),
            SelectionStartKind::Simple, 0, modelSelection.getPosition(), 0));
    }

    // 对位 readonly modelState: SingleCursorState。
    SingleCursorState modelState;
    // 对位 readonly viewState: SingleCursorState。
    SingleCursorState viewState;
};

// ==================== cursorCommon.ts 其余具名契约 ====================

// 对位 IColumnSelectData（cursorCommon.ts:22）。
struct IColumnSelectData
{
    bool isReal = false;          // :23
    int fromViewLineNumber = 0;   // :24
    int fromViewVisualColumn = 0; // :25
    int toViewLineNumber = 0;     // :26
    int toViewVisualColumn = 0;   // :27
};

// 对位 EditOperationType（cursorCommon.ts:34 const enum）：用于 undo/redo 的操作类型。
// 数值逐字对齐基准（注意跳过 1）。
enum class EditOperationType
{
    Other = 0,                  // :35
    DeletingLeft = 2,           // :37
    DeletingRight = 3,          // :38
    TypingOther = 4,            // :39
    TypingFirstSpace = 5,       // :40
    TypingConsecutiveSpace = 6, // :41
};

// 对位 CharacterMap（cursorCommon.ts:43）：[char: string]: string。
using CharacterMap = QMap<QString, QString>;

// 对位 ICursorSimpleModel（cursorCommon.ts:253）：光标逻辑所需的模型只读面。
// PositionAffinity 本仓无具名承载，normalizePosition 以 int 承载 affinity。
class ICursorSimpleModel
{
public:
    virtual ~ICursorSimpleModel() = default;
    virtual int getLineCount() const = 0;                                                             // :254
    virtual QString getLineContent(int lineNumber) const = 0;                                         // :255
    virtual int getLineMinColumn(int lineNumber) const = 0;                                           // :256
    virtual int getLineMaxColumn(int lineNumber) const = 0;                                           // :257
    virtual int getLineFirstNonWhitespaceColumn(int lineNumber) const = 0;                            // :258
    virtual int getLineLastNonWhitespaceColumn(int lineNumber) const = 0;                             // :259
    virtual core::Position normalizePosition(const core::Position &position, int affinity) const = 0; // :260
    virtual int getLineIndentColumn(int lineNumber) const = 0;                                        // :266
};

// 对位 EditOperationResult（cursorCommon.ts:402）：一次编辑操作的结果描述。
// commands 元素 ICommand 本仓无具名承载，以 QVariant 承载；followUp 同步回调（基准返回 Promise）。
struct EditOperationResult
{
    EditOperationResult(EditOperationType type, std::vector<QVariant> commands, bool shouldPushStackElementBefore,
                        bool shouldPushStackElementAfter)
        : type(type), commands(std::move(commands)), shouldPushStackElementBefore(shouldPushStackElementBefore),
          shouldPushStackElementAfter(shouldPushStackElementAfter)
    {
    }
    EditOperationType type;                                                                           // :405
    std::vector<QVariant> commands;                                                                   // :406
    bool shouldPushStackElementBefore = false;                                                        // :407
    bool shouldPushStackElementAfter = false;                                                         // :408
    std::function<std::optional<EditOperationResult>(const std::vector<core::Selection> &)> followUp; // :414
};

// 对位 CursorConfiguration（cursorCommon.ts:51）：光标移动的一组静态配置。
// 各策略枚举本仓无具名承载，以 QString 承载（逐字对齐基准取值）；复杂对象以 QVariant。
struct CursorConfiguration
{
    bool readOnly = false;                         // :54
    int tabSize = 0;                               // :55
    int indentSize = 0;                            // :56
    bool insertSpaces = false;                     // :57
    bool stickyTabStops = false;                   // :58
    int pageSize = 0;                              // :59
    int lineHeight = 0;                            // :60
    double typicalHalfwidthCharacterWidth = 0.0;   // :61
    bool useTabStops = false;                      // :62
    bool trimWhitespaceOnDelete = false;           // :63
    QString wordSeparators;                        // :64
    bool emptySelectionClipboard = false;          // :65
    bool copyWithSyntaxHighlighting = false;       // :66
    bool multiCursorMergeOverlapping = false;      // :67
    QString multiCursorPaste;                      // :68 'spread' | 'full'
    int multiCursorLimit = 0;                      // :69
    QString autoClosingBrackets;                   // :70
    QString autoClosingComments;                   // :71
    QString autoClosingQuotes;                     // :72
    QString autoClosingDelete;                     // :73
    QString autoClosingOvertype;                   // :74
    QString autoSurround;                          // :75
    QString autoIndent;                            // :76
    QVariant autoClosingPairs;                     // :77
    CharacterMap surroundingPairs;                 // :78
    std::optional<QString> blockCommentStartToken; // :79
    QVariant shouldAutoCloseBefore;                // :80 {quote/bracket/comment}
    std::vector<QString> wordSegmenterLocales;     // :81
    bool overtypeOnPaste = false;                  // :82
};

} // namespace nextpilot::plotscope::editor
