#pragma once

// 对位 VSCode src/vs/editor/common/commands/surroundSelectionCommand.ts：
// SurroundSelectionCommand / CompositionSurroundSelectionCommand implements ICommand。
// 类名、构造参数、字段、方法名逐字对齐基准。
// C++ 承载差异：computeCursorState 返回 ICursorState（本仓 ICommand 契约，基准返回 Selection）。

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"

#include <QString>

namespace nextpilot::plotscope::editor::commands {

// 对位 surroundSelectionCommand.ts :13 SurroundSelectionCommand implements ICommand。
class SurroundSelectionCommand : public ICommand
{
public:
    SurroundSelectionCommand(const core::Selection &range, const QString &charBeforeSelection,
                             const QString &charAfterSelection)
        : m_range(range), m_charBeforeSelection(charBeforeSelection), m_charAfterSelection(charAfterSelection)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(
            core::Range(m_range.startLineNumber, m_range.startColumn, m_range.startLineNumber, m_range.startColumn),
            m_charBeforeSelection);
        // 基准 :607 传 charAfter || null（空串时 addTrackedEditOperation 忽略），C++ 以空串承载。
        builder.addTrackedEditOperation(
            core::Range(m_range.endLineNumber, m_range.endColumn, m_range.endLineNumber, m_range.endColumn),
            m_charAfterSelection);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range firstOperationRange = inverseEditOperations.at(0).range;
        const core::Range secondOperationRange = inverseEditOperations.at(1).range;
        core::Selection sel(firstOperationRange.endLineNumber, firstOperationRange.endColumn,
                            secondOperationRange.endLineNumber,
                            secondOperationRange.endColumn - m_charAfterSelection.size());
        ICursorState st;
        st.inSelectionMode = true;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Selection m_range;
    QString m_charBeforeSelection;
    QString m_charAfterSelection;
};

// 对位 surroundSelectionCommand.ts :40 CompositionSurroundSelectionCommand implements ICommand。
class CompositionSurroundSelectionCommand : public ICommand
{
public:
    CompositionSurroundSelectionCommand(const core::Position &position, const QString &text, const QString &charAfter)
        : m_position(position), m_text(text), m_charAfter(charAfter)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        Q_UNUSED(model);
        builder.addTrackedEditOperation(
            core::Range(m_position.lineNumber, m_position.column, m_position.lineNumber, m_position.column),
            m_text + m_charAfter);
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto inverseEditOperations = helper.getInverseEditOperations();
        const core::Range opRange = inverseEditOperations.first().range;
        core::Selection sel(opRange.endLineNumber, opRange.startColumn, opRange.endLineNumber,
                            opRange.endColumn - m_charAfter.size());
        ICursorState st;
        st.inSelectionMode = true;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Position m_position;
    QString m_text;
    QString m_charAfter;
};

} // namespace nextpilot::plotscope::editor::commands
