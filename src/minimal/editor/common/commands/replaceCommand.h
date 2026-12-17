#pragma once

// 对位 VSCode src/vs/editor/common/commands/replaceCommand.ts：一组实现 ICommand 的
// 替换命令。类名、构造参数、字段逐字对齐基准；方法名 getEditOperations /
// computeCursorState 对齐。
// C++ 承载差异（与 editorCommon.h 的 ICommand 接口一致）：
//   computeCursorState 返回 ICursorState（基准返回 Selection）——本仓 ICommand 契约；
//   string | null 的 _selectionId 用 std::optional<QString> 承载。

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::editor::commands {

// 前置声明（类方法先于定义使用，对位 :190 addPositiveOffsetToModelPosition）。
core::Position addPositiveOffsetToModelPosition(ITextModel *model, const core::Position &position, int offset);

// 对位 replaceCommand.ts :11 ReplaceCommand implements ICommand。
class ReplaceCommand : public ICommand
{
public:
    ReplaceCommand(const core::Range &range, const QString &text, bool insertsAutoWhitespace = false)
        : m_range(range), m_text(text)
    {
        this->insertsAutoWhitespace = insertsAutoWhitespace;
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(m_range, m_text);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        return cursorStateFrom(
            core::Selection(srcRange.endLineNumber, srcRange.endColumn, srcRange.endLineNumber, srcRange.endColumn));
    }

protected:
    core::Range m_range;
    QString m_text;

    // 本仓承载：把基准返回的 Selection 折进 ICursorState（光标折叠在该选区 position 上）。
    static ICursorState cursorStateFrom(const core::Selection &sel)
    {
        ICursorState st;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }
};

// 对位 replaceCommand.ts :33 ReplaceOvertypeCommand implements ICommand。
class ReplaceOvertypeCommand : public ICommand
{
public:
    ReplaceOvertypeCommand(const core::Range &range, const QString &text, bool insertsAutoWhitespace = false)
        : m_range(range), m_text(text)
    {
        this->insertsAutoWhitespace = insertsAutoWhitespace;
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        const core::Position initialStartPosition = m_range.getStartPosition();
        const core::Position initialEndPosition = m_range.getEndPosition();
        const int initialEndLineNumber = initialEndPosition.lineNumber;
        const int offsetDelta = m_text.size() + (m_range.isEmpty() ? 0 : -1);
        core::Position endPosition = addPositiveOffsetToModelPosition(model, initialEndPosition, offsetDelta);
        if (endPosition.lineNumber > initialEndLineNumber)
        {
            endPosition = core::Position(initialEndLineNumber, model->getLineMaxColumn(initialEndLineNumber));
        }
        const core::Range replaceRange = core::Range::fromPositions(initialStartPosition, endPosition);
        builder.addTrackedEditOperation(replaceRange, m_text);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        core::Selection sel(srcRange.endLineNumber, srcRange.endColumn, srcRange.endLineNumber, srcRange.endColumn);
        ICursorState st;
        st.position = sel.getPosition();
        st.selectionStart = sel.getSelectionStart();
        return st;
    }

private:
    core::Range m_range;
    QString m_text;
};

// 对位 replaceCommand.ts :66 ReplaceCommandThatSelectsText implements ICommand。
class ReplaceCommandThatSelectsText : public ICommand
{
public:
    ReplaceCommandThatSelectsText(const core::Range &range, const QString &text) : m_range(range), m_text(text) {}

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(m_range, m_text);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        const core::Selection sel = core::Selection::selectionFromRange(srcRange);
        ICursorState st;
        st.inSelectionMode = true;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Range m_range;
    QString m_text;
};

// 对位 replaceCommand.ts :87 ReplaceCommandWithoutChangingPosition implements ICommand。
class ReplaceCommandWithoutChangingPosition : public ICommand
{
public:
    ReplaceCommandWithoutChangingPosition(const core::Range &range, const QString &text,
                                          bool insertsAutoWhitespace = false)
        : m_range(range), m_text(text)
    {
        this->insertsAutoWhitespace = insertsAutoWhitespace;
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(m_range, m_text);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        core::Selection sel(srcRange.startLineNumber, srcRange.startColumn, srcRange.startLineNumber,
                            srcRange.startColumn);
        ICursorState st;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Range m_range;
    QString m_text;
};

// 对位 replaceCommand.ts :110 ReplaceCommandWithOffsetCursorState implements ICommand。
class ReplaceCommandWithOffsetCursorState : public ICommand
{
public:
    ReplaceCommandWithOffsetCursorState(const core::Range &range, const QString &text, int lineNumberDeltaOffset,
                                        int columnDeltaOffset, bool insertsAutoWhitespace = false)
        : m_range(range), m_text(text), m_columnDeltaOffset(columnDeltaOffset),
          m_lineNumberDeltaOffset(lineNumberDeltaOffset)
    {
        this->insertsAutoWhitespace = insertsAutoWhitespace;
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(m_range, m_text);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        const core::Position end = srcRange.getEndPosition();
        core::Selection sel(end.lineNumber + m_lineNumberDeltaOffset, end.column + m_columnDeltaOffset,
                            end.lineNumber + m_lineNumberDeltaOffset, end.column + m_columnDeltaOffset);
        ICursorState st;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Range m_range;
    QString m_text;
    int m_columnDeltaOffset = 0;
    int m_lineNumberDeltaOffset = 0;
};

// 对位 replaceCommand.ts :137 ReplaceOvertypeCommandOnCompositionEnd implements ICommand。
class ReplaceOvertypeCommandOnCompositionEnd : public ICommand
{
public:
    explicit ReplaceOvertypeCommandOnCompositionEnd(const core::Range &range) : m_range(range) {}

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        const QString text = model->getValueInRange(m_range);
        const core::Position initialEndPosition = m_range.getEndPosition();
        const int initialEndLineNumber = initialEndPosition.lineNumber;
        core::Position endPosition = addPositiveOffsetToModelPosition(model, initialEndPosition, text.size());
        if (endPosition.lineNumber > initialEndLineNumber)
        {
            endPosition = core::Position(initialEndLineNumber, model->getLineMaxColumn(initialEndLineNumber));
        }
        const core::Range replaceRange = core::Range::fromPositions(initialEndPosition, endPosition);
        builder.addTrackedEditOperation(replaceRange, QString{});
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range srcRange = inverseEditOperations.first().range;
        core::Selection sel(srcRange.endLineNumber, srcRange.endColumn, srcRange.endLineNumber, srcRange.endColumn);
        ICursorState st;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Range m_range;
};

// 对位 replaceCommand.ts :164 ReplaceCommandThatPreservesSelection implements ICommand。
class ReplaceCommandThatPreservesSelection : public ICommand
{
public:
    ReplaceCommandThatPreservesSelection(const core::Range &editRange, const QString &text,
                                         const core::Selection &initialSelection, bool forceMoveMarkers = false)
        : m_range(editRange), m_text(text), m_initialSelection(initialSelection), m_forceMoveMarkers(forceMoveMarkers)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(m_range, m_text, m_forceMoveMarkers);
        builder.trackSelection(m_initialSelection);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const core::Selection sel = helper.getTrackedSelection(QString{});
        ICursorState st;
        st.inSelectionMode = true;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Range m_range;
    QString m_text;
    core::Selection m_initialSelection;
    bool m_forceMoveMarkers = false;
    std::optional<QString> m_selectionId;
};

// 对位 replaceCommand.ts :190 addPositiveOffsetToModelPosition(model, position, offset)。
inline core::Position addPositiveOffsetToModelPosition(ITextModel *model, const core::Position &position, int offset)
{
    if (offset < 0)
    {
        return position;
    }
    const int lineCount = model->getLineCount();
    core::Position endPosition(lineCount, model->getLineMaxColumn(lineCount));
    for (int lineNumber = position.lineNumber; lineNumber <= lineCount; lineNumber++)
    {
        if (lineNumber == position.lineNumber)
        {
            const int futureOffset = offset - model->getLineMaxColumn(position.lineNumber) + position.column;
            if (futureOffset <= 0)
            {
                return core::Position(position.lineNumber, position.column + offset);
            }
            offset = futureOffset;
        }
        else
        {
            const int futureOffset = offset - model->getLineMaxColumn(lineNumber);
            if (futureOffset <= 0)
            {
                return core::Position(lineNumber, offset);
            }
            offset = futureOffset;
        }
    }
    return endPosition;
}

} // namespace nextpilot::plotscope::editor::commands
